-- SPDX-License-Identifier: GPL-3.0-or-later

local opening = (...).opening_events

local function declare()
  for _, version in ipairs(opening.named_versions) do
    for _, event in ipairs(opening.by_named_version[version]) do
      host.declare(event)
    end
  end
  return nil
end

local function select_named()
  for _, version in ipairs(opening.named_versions) do
    if host.has_feature("world-schedule-stateless-v" .. version) then
      for _, event in ipairs(opening.by_named_version[version]) do
        if host.declared(event) then host.allow_named(event) end
      end
    end
  end
  return nil
end

return {run = declare, select = select_named}
