local function motion(previous, current)
    if previous ~= current then
        return 1
    end
    return -1
end

local function destruct(installed)
    if not installed then
        return false
    end
    host.replace_gateway("Gateway ALPHA       ", 60, 1, 24)
    host.gateway_file("File_Copier", 1, 1, 14)
    host.gateway_file("File_Deleter", 1, 1, 15)
    host.gateway_file("Tutorial", 4, 10, 17)
    return true
end

return {motion = motion, destruct = destruct}
