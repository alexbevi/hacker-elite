-- SPDX-License-Identifier: GPL-3.0-or-later
-- Definition identities and native ordering/quotes: docs/evidence/gateway-catalogue.md.
local text = {
  ["Gateway ALPHA       "] = "alpha",
  ["Gateway ALPHA  /CPU       "] = "alpha-cpu",
  ["Gateway ALPHA  /MEMORY "] = "alpha-memory",
  ["The VIRTUANET R-Access Gateway"] = "virtuanet",
  ["The KRONOS Corp 80-860 Gateway"] = "kronos",
  ["The ZION-780 series Workstation"] = "zion",
  ["The UNITY High-Security platform"] = "unity",
  ["The AM-CORE File Server"] = "am-core",
  ["The OMEGA Parallel Supercomputer        "] = "omega",
  ["The TRINITY-1686a gateway"] = "trinity",
}
local prefix = "org.hackerelite.base:gateway.catalogue.definition."

-- Lua's ordinary string comparison uses locale collation; native strcmp does not.
local function bytes_before(a, b)
  for i = 1, math.min(#a, #b) do
    local left, right = string.byte(a, i), string.byte(b, i)
    if left ~= right then return left < right end
  end
  return #a < #b
end

return {
  catalogue = function()
    local entries = {}
    for i = 1, host.count() do
      if host.value(i, "cpus") > 0 and host.value(i, "memory") > 0
          and host.value(i, "bandwidth") > 0 then
        local name = host.name(i)
        local id
        if host.value(i, "dynamic") == 0 then
          id = assert(text[name], "Gateway definition needs a content text mapping")
        end
        entries[#entries + 1] = {source = i, name = name, id = id, cost = host.value(i, "cost")}
      end
    end
    table.sort(entries, function(a, b)
      if a.cost ~= b.cost then return a.cost < b.cost end
      return bytes_before(a.name, b.name)
    end)
    for _, entry in ipairs(entries) do
      if entry.id then
        host.offer(entry.source, prefix .. entry.id .. ".name", prefix .. entry.id .. ".description")
      else
        host.offer(entry.source, "", "")
      end
    end
    return nil
  end,
  quote = function(candidate, current)
    return host.value(candidate, "cost") - (host.value(current, "cost") * 3) // 4
  end,
}
