-- SPDX-License-Identifier: GPL-3.0-or-later

local function controls()
  local prefix = "logmodifier_"
  local suffix = " " .. host.instance()
  local names = {"editor", "fromip", "data1", "type", "commit", "close"}
  local by_role = {}
  for _, name in ipairs(names) do
    by_role[name] = prefix .. name .. suffix
  end
  return by_role
end

local function keep()
  local ids = controls()
  local draft = {}
  for _, role in ipairs({"fromip", "data1", "type"}) do
    local id = ids[role]
    draft[id] = {handle = host.control(id), value = host.caption(id)}
  end
  host.mouse(ids.close, false)
  assert(host.diagnostic() == "")
  for id, prior in pairs(draft) do
    assert(host.control(id) == prior.handle and host.caption(id) == prior.value, id)
  end
  return nil
end

local function close()
  local ids = controls()
  local submit = host.control(ids.commit)
  local edit_type = host.control(ids.type)
  host.mouse(ids.close, false)
  for _, id in pairs(ids) do assert(not host.exists(id), id) end
  host.activate_retired(submit)
  host.activate_retired(edit_type)
  host.advance(100)
  assert(host.diagnostic() == "" and not host.exists(ids.editor))
  return nil
end

return {keep = keep, close = close}
