-- SPDX-License-Identifier: GPL-3.0-or-later

local function apply(prepare, capture_contacts)
  prepare()
  capture_contacts()
end

return {apply = apply}
