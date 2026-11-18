-- SPDX-License-Identifier: GPL-3.0-or-later
local suffixes={SCIENTIFIC="rsrch",RESEARCH="rsrch",CORPORATE="corp",CUSTOMER="custmr",SOFTWARE="softw"}
local function half(value)
    return value<0 and -((-value)//2) or value//2
end
local function contains(text,prefix)
    for i=1,#text-#prefix+1 do
        if text:sub(i,i+#prefix-1)==prefix then return true end
    end
    return false
end
local function last_space(text)
    for i=#text,1,-1 do
        if text:byte(i)==32 then return i end
    end
end
local function index_prefix(text)
    local i=1
    while i<=#text do
        local byte=text:byte(i)
        if byte~=32 and (byte<9 or byte>13) then break end
        i=i+1
    end
    local sign=text:byte(i)
    local negative=sign==45
    if sign==43 or negative then i=i+1 end
    local start=i
    local limit=negative and 2147483648 or 2147483647
    local value=0
    while i<=#text do
        local byte=text:byte(i)
        if byte<48 or byte>57 then break end
        value=value*10+(byte-48)
        if value>limit then return nil,true end
        i=i+1
    end
    if i==start then return nil,false end
    return negative and -value or value,false
end
local function partial_payment(size,total,payment)
    if total==0 then return 100 end
    local value=host.ext_mul(host.ext_div(host.ext_integer(size),host.ext_integer(total)),host.ext_integer(payment))
    -- Invalid masked FISTP yields integer indefinite, then the native minimum applies.
    if host.ext_compare(value,host.ext_integer(0))<0 or host.ext_compare(value,host.ext_number(2147483648.0))>=0 then
        return 100
    end
    return math.max(100,(host.ext_truncate(value)//100)*100)
end
return {evaluate=function(count,total,payment,category)
    if not host.source_known() then return "source-unavailable" end
    local suffix=suffixes[category]
    if not suffix then return "unsupported-category" end
    local company=host.source_company()
    local prefix=#company<4 and company or company:sub(1,4).."-"..suffix
    if not host.delivery_known() then return "delivery-unavailable" end
    if count<0 then return "unsupported-count" end
    local seen,size,encrypted,index={},0,false,nil
    for i=0,host.file_count()-1 do
        if host.file_exists(i) and contains(host.file_title(i),prefix) then
            if host.file_encrypted(i)~=0 then encrypted=true
            else
                local title=host.file_title(i)
                local last=last_space(title)
                if last then
                    local parsed,overflow=index_prefix(title:sub(last+1))
                    if overflow and count>0 then return "indeterminate-index" end
                    if parsed~=nil then index=parsed end
                    if index==nil and count>0 then return "indeterminate-index" end
                    if index~=nil and index>=0 and index<count and not seen[index] then
                        size=((size+host.file_size(i)+0x80000000)&0xffffffff)-0x80000000
                        seen[index]=true
                    end
                end
            end
        end
    end
    if size==0 then return encrypted and "encrypted-files" or "missing-files" end
    if size<half(total) then return encrypted and "insufficient-encrypted-data" or "insufficient-data" end
    if size==total then return "completed" end
    host.payment(partial_payment(size,total,payment))
    return "partial"
end}
