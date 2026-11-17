-- SPDX-License-Identifier: GPL-3.0-or-later
-- Deliberately faster than native: two work units per byte, without RNG draws.
return {
    target = function(secret, difficulty, security, locked)
        host.publish(2, 2, 0, locked, string.rep("x", #secret), "active", 0)
        return nil
    end,
    password = function(secret, difficulty, locked)
        host.publish(2, 2, 0, locked, string.rep("x", #secret), "active", 0)
        return nil
    end,
    advance = function(secret, nominal, threshold, counter, locked, guess, work, visible, target_alive)
        if not visible or #secret == 0 or work == 0 then
            host.publish(nominal, threshold, counter, locked, guess, "idle", 0)
            return nil
        end
        local events = 0
        for _ = 1, work do
            if not target_alive then
                host.publish(nominal, threshold, counter, locked, guess, "retired", events)
                return nil
            end
            if locked >= #secret then
                host.publish(nominal, threshold, counter, locked, guess, "complete", events)
                return nil
            end
            counter = counter + 1
            if counter >= 2 then
                locked, counter, events = locked + 1, 0, events + 1
                guess = secret:sub(1, locked) .. string.rep("x", #secret - locked)
            end
        end
        host.publish(nominal, threshold, counter, locked, guess, "active", events)
        return nil
    end,
}
