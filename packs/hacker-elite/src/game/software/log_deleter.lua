-- SPDX-License-Identifier: GPL-3.0-or-later
-- Native work order and retained evidence: docs/evidence/access-log-tracing.md.
local function state()
    return {phase=host.work("phase"), slot=host.work("slot"), cursor=host.work("cursor"),
        required=host.work("required"), completed=host.work("completed"), shift=host.work("shift_work")}
end
local function publish(s, outcome)
    host.publish(s.phase,s.slot,s.cursor,s.required,s.completed,s.shift,outcome)
end
local function sample(s, outcome)
    host.sample(s.phase,s.slot,s.cursor,s.required,s.completed,s.shift,outcome)
end
local function target(version, slot)
    local s=state()
    if s.phase~=0 then publish(s,"busy"); return nil end
    if version~=1 and version~=2 and version~=3 and version~=4 then publish(s,"unsupported"); return nil end
    if not host.present(slot) then
        if version~=4 then publish(s,"empty"); return nil end
        local before,after=false,false
        for i=0,host.count()-1 do
            if host.present(i) then
                if i<slot then before=true elseif i>slot then after=true end
            end
        end
        if not before or not after then publish(s,"empty"); return nil end
    end
    s.slot,s.required,s.completed=slot,60,0
    publish(s,"admitted")
    return nil
end
local function less(a,b)
    for i=1,math.min(#a,#b) do
        local x,y=string.byte(a,i),string.byte(b,i)
        if x~=y then return x<y end
    end
    return #a<#b
end
local function random_location()
    -- Sorted keys and insertion indices reconstruct the native tree in one pass.
    local ordered,stack={},{}
    for i=0,host.location_count()-1 do
        ordered[#ordered+1]={index=i,address=host.location(i)}
    end
    table.sort(ordered,function(a,b) return less(a.address,b.address) end)
    local root
    for _,node in ipairs(ordered) do
        while #stack>0 and stack[#stack].index>node.index do node.left=table.remove(stack) end
        if #stack>0 then stack[#stack].right=node else root=node end
        stack[#stack+1]=node
    end
    if not root then error("No location for replacement evidence") end
    local locations={}
    stack={root}
    while #stack>0 do
        local node=table.remove(stack)
        locations[#locations+1]=node.address
        if node.right then stack[#stack+1]=node.right end
        if node.left then stack[#stack+1]=node.left end
    end
    local index = (host.random(0, 0x7fffffff) * #locations) >> 31
    return locations[index + 1]
end
local function replacement(s, version)
    local date=host.date(s.slot)
    host.clear(s.slot)
    if version==1 or version==2 then
        host.replace(s.slot,date,version==1 and "Unknown" or " "," ",-1,0)
    elseif version==3 then
        for i=0,host.count()-1 do
            if host.present(i) and host.source(i)~="127.0.0.1" then
                host.copy(s.slot,i,date,0)
                return
            end
        end
        host.replace(s.slot,date,random_location()," ",1,0)
        host.set_data(s.slot,0,host.file_access_text())
    end
end
local function advance(version, units, connected)
    local s,outcome=state(),"unchanged"
    while units>0 do
        if s.phase==0 then
            if s.slot<0 then break end
            units=units-1
            if host.present(s.slot) then s.phase,outcome=1,"removing" else
                s.phase,s.cursor,s.shift,outcome=2,s.slot,0,"shifting"
            end
        elseif s.phase==1 then
            if not host.present(s.slot) then s.phase,outcome=3,"lost-slot"; sample(s,outcome); break end
            if not connected then outcome="disconnected"; break end
            local consumed=math.min(units,math.max(1,s.required-s.completed))
            s.completed,units=s.completed+consumed,units-consumed
            if s.completed>=s.required then
                if version==4 then
                    host.clear(s.slot)
                    s.phase,s.cursor,s.shift,outcome=2,s.slot,0,"shifting"
                elseif version==1 or version==2 or version==3 then
                    replacement(s,version)
                    s.phase,outcome=3,"modified"
                else outcome="unsupported"; sample(s,outcome); break end
            end
        elseif s.phase==2 then
            if not connected then outcome="disconnected"; break end
            local consumed=math.min(units,math.max(1,21-s.shift))
            s.shift,units=s.shift+consumed,units-consumed
            if s.shift>20 then
                if s.cursor<host.count()-1 then
                    if host.present(s.cursor+1) then host.shift(s.cursor) end
                    s.cursor=s.cursor+1
                    outcome="shifting"
                else
                    host.resize(host.count()-1)
                    s.phase,outcome=3,"compacted"
                end
                s.shift=0
            end
        else
            s.phase,s.slot,s.required,s.completed=0,-1,0,0
            outcome="finished"
            sample(s,outcome)
            break
        end
        sample(s,outcome)
    end
    publish(s,outcome)
    return nil
end
return {target=target,advance=advance}
