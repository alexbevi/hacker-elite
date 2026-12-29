-- SPDX-License-Identifier: GPL-3.0-or-later

local function verify(custom)
    assert(host.payment() == 779, "The offer must observe the rank after processing mail")
    if custom then
        assert(host.maximum_payment() == 987)
        assert(host.answer_producer() == "org.example.expiry:offer-contacts")
        assert(host.answer() == "The replacement Contact approved these terms.")
    else
        assert(host.maximum_payment() == 856 and host.answer() == "")
    end
    return nil
end

return { verify = verify }
