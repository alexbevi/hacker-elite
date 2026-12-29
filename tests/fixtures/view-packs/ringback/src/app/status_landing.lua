-- SPDX-License-Identifier: GPL-3.0-or-later
local function handle(site, operation)
  if site == "gateway" then host.present("links", "gateway.links", "") end
  if site == "company-public" then
    assert(operation == "fixture.status")
    host.present("timed-form", operation, "")
  end
  return ""
end

return {handle = handle}
