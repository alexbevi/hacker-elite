-- SPDX-License-Identifier: GPL-3.0-or-later

local function route(recipient, contact_available)
  if contact_available then return "campaign" end
  if recipient == "internal@ARC.net" or recipient == "internal@Arunmor.net" then
    return "retain"
  end
  return "ordinary"
end

return { route = route }
