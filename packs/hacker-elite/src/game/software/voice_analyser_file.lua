-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose(phone, name)
  host.recording(phone .. " " .. name, 1, 1, 0, 0, 1.0, 0)
  return nil
end

return { compose = compose }
