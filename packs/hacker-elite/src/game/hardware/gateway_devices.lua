local function motion(previous, current)
    if previous ~= current then
        return 1
    end
    return -1
end

local function reset_gateway()
    host.replace_gateway("Gateway ALPHA       ", 60, 1, 24)
    host.gateway_file("File_Copier", 1, 1, 14)
    host.gateway_file("File_Deleter", 1, 1, 15)
    host.gateway_file("Tutorial", 4, 10, 17)
    return true
end

local function destruct(installed)
    return installed and reset_gateway()
end

local function revelation(elapsed, released)
    return elapsed > 10 and not released and reset_gateway()
end

return {motion = motion, destruct = destruct, revelation = revelation}
