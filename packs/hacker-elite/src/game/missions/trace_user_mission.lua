-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    evaluate = function(hacker, receiver_known, receiver, body)
        if host.ascii_contains(body, hacker) then return "completed" end
        if not receiver_known then return "unsupported" end
        if host.ascii_contains(body, receiver) then return "receiver-only" end
        return "not-responsible"
    end
}
