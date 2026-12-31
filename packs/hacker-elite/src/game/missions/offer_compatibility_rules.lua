-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.bind("missions.generate", "missions.contact-facts")
  return nil
end

return {select = select}
