-- SPDX-License-Identifier: GPL-3.0-or-later
local function outcome(value)
  host.debug("mission", value == "unmatched" and 3 or 2, "candidate file claim outcome=" .. value)
  return value
end
return {
  evaluate = function(recipient, body, contact, description, target, attached, title, file_type,
      size, encrypted, compressed, version, software_type)
    if recipient ~= contact or not host.contains(body, description) then
      return outcome("unmatched")
    end
    if target == "ALL" then return outcome("unsupported") end
    if not attached or title ~= target then return outcome("missing-file") end
    if encrypted > 0 then return outcome("encrypted-file") end
    return outcome("completed")
  end
}
