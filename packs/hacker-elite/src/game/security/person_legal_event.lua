-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == "v1"
end

local function dispatch()
  local kind = host.legal_event_kind()
  local subject = host.legal_subject()
  if kind == "arrest-warning" or kind == "shot-by-feds-warning" then
    host.warn_person_legal(subject)
  elseif kind == "arrest" or kind == "shot-by-feds" then
    host.resolve_person_legal(subject)
  else
    error("Unknown person legal event kind")
  end
  return nil
end

return { accepts = accepts, dispatch = dispatch }
