-- SPDX-License-Identifier: GPL-3.0-or-later

local roles = {"ocp-notice", "sjgames-notice", "uplink-credits"}

local function run()
    for _, role in ipairs(roles) do
        if host.role_missing(role) then host.recover_notice(role) end
    end
    return nil
end

return {run = run}
