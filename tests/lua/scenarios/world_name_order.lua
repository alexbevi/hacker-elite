-- SPDX-License-Identifier: GPL-3.0-or-later

local function verify()
    assert(host.log_count() == 2)
    assert(host.last_log_source() == "77.8.9.10")
    assert(host.same_rng())
    return nil
end

return {verify = verify}
