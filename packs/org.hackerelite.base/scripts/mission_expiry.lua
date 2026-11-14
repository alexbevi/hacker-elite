-- SPDX-License-Identifier: GPL-3.0-or-later
-- The native backward loop does not visit index zero.
return {
    expire=function(now)
        for index = host.offer_count(), 2, -1 do
            if host.offer_date(index) + 43200 * 60 < now then
                host.remove(host.offer_id(index))
            end
        end
        return nil
    end,
    next_deadline=function(date, initial) return initial and date or date + 10080 * 60 end
}
