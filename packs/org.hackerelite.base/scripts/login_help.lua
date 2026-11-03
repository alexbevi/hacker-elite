-- SPDX-License-Identifier: GPL-3.0-or-later
-- Recovered login creation policy; see docs/evidence/login-help.md.
return {
    start = function()
        host.reveal_caption("org.hackerelite.base:login.help.body", 50)
        return nil
    end
}
