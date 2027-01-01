-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    open = function(date)
        if host.special_completed(10) == 0 then
            -- Notification type 12 uses its own act in the shared scene queue.
            host.schedule_scene(date + 7 * 24 * 60 * 60, 12, 1)
        end
        return nil
    end
}
