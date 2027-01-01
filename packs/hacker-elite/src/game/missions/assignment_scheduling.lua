-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
    local deadline = host.authored_deadline()
    if deadline ~= 0 then
        host.queue_assignment_deadline("mission-deadline", deadline)
    end
    return nil
end

return { run = run }
