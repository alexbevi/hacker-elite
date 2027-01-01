-- SPDX-License-Identifier: GPL-3.0-or-later

local resolutions = {
  {800, 600},
  {1024, 768},
  {1280, 720},
  {1280, 960},
  {1600, 900},
  {1920, 1080},
}

local function compose()
  for _, resolution in ipairs(resolutions) do
    host.preset(resolution[1], resolution[2])
  end
  return nil
end

return {compose = compose}
