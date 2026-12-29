-- SPDX-License-Identifier: GPL-3.0-or-later

local function configure()
  host.cue("mouseclick.wav", 25)
  return nil
end

return { configure = configure }
