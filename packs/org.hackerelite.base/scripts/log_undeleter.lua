-- SPDX-License-Identifier: GPL-3.0-or-later
local function state()
    return {phase=host.work("phase"), slot=host.work("slot"),
        required=host.work("required"), completed=host.work("completed")}
end
local function publish(s, outcome)
    host.publish(s.phase,s.slot,s.required,s.completed,outcome)
end
local function sample(s, outcome)
    host.sample(s.phase,s.slot,s.required,s.completed,outcome)
end
local function target(version, slot)
    local s=state()
    if s.phase~=0 then publish(s,"busy"); return nil end
    if not host.pair(slot) then publish(s,"empty"); return nil end
    s.slot,s.required,s.completed=slot,60,0
    publish(s,"admitted")
    return nil
end
local function advance(version, units, connected)
    local s,outcome=state(),"unchanged"
    while units>0 do
        if s.phase==0 then
            if s.slot<0 then break end
            units=units-1
            s.phase,outcome=1,"recovering"
        elseif s.phase==1 then
            if not connected then outcome="disconnected"; break end
            if not host.pair(s.slot) then s.phase,outcome=2,"lost-slot"; sample(s,outcome); break end
            local consumed=math.min(units,math.max(1,s.required-s.completed))
            s.completed,units=s.completed+consumed,units-consumed
            outcome="recovering"
            if s.completed>=s.required then
                host.restore()
                s.phase,outcome=2,"restored"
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
