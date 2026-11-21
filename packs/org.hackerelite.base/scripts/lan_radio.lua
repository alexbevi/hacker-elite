-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    select_receiver = function(frequency, nodes)
        for ordinal = 0, nodes - 1 do
            if host.receiver_frequency(ordinal) == frequency then return ordinal end
        end
        return -1
    end
}
