-- SPDX-License-Identifier: GPL-3.0-or-later
local internal = "128.185.0.8"
local denied = {
  ["campaign.versions.read"] = true,
  ["help.read"] = true,
  ["news.read"] = true,
  ["host.admin"] = true,
}

local function connection()
  return "allowed"
end

local function deny()
  host.deny()
  return nil
end

local function authenticate(address, name, code, registered_name, registered_code)
  if address ~= internal or name ~= registered_name or code ~= registered_code then return deny() end
  host.grant(name, 5)
  return nil
end

local function credential(address, name, registered_name, registered_code)
  if address ~= internal or name ~= registered_name then return deny() end
  host.credential(name, registered_code, 5, 300)
  return nil
end

local function permits(address, name, security, operation)
  return address == internal and not denied[operation]
end

return {
  connection = connection,
  authenticate = authenticate,
  credential = credential,
  password = deny,
  cypher = deny,
  permits = permits,
}
