-- SPDX-License-Identifier: GPL-3.0-or-later
local function run(replaced)
    assert(host.tab() == "userid_name")
    assert(host.tab() == "userid_code")
    if replaced then
        assert(host.help(40) == "New User")
        assert(host.pixel(72, 60) == 0x5a465f)
        assert(host.pixel(238, 80) == 0x8000bf)
        assert(host.hit(240, 80) == "userid_name")
        assert(host.hit(610, 292) == "username 1")
        assert(host.click(976, 448) == "")
        assert(host.click(72, 60) == "new")
        assert(host.click(240, 160) == "load")
    else
        assert(host.help(40) == "")
        assert(host.pixel(976, 448) == 0x323241)
        assert(host.hit(470, 485) == "userid_name")
        assert(host.hit(70, 505) == "username 1")
        assert(host.click(976, 448) == "new")
        assert(host.click(548, 554) == "load")
    end
    return nil
end

return {run = run}
