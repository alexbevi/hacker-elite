-- SPDX-License-Identifier: GPL-3.0-or-later
-- Raw status values are record data, independent of catalog-owned screen text.
local marital = {"Single", "Married", "Seperated", "Divorced", "Widowed"}
local personal = {"Employed", "Un-Employed", "Student", "Self-Employed", "Deceased"}

local function generate(name, age)
    local month = host.random(1, 12)
    local day = host.random(1, 28)
    local social = host.random(0, 99999998) + 10000000
    local marriage = marital[host.random(1, #marital)]
    local status = personal[host.random(1, #personal)]
    host.field("Name", name)
    host.field("D.O.B", string.format("%d - %d - %d", day, month, 2010 - age))
    host.field("Social Security", tostring(social))
    host.field("Marital Status", marriage)
    host.field("Personal Status", status)
    return nil
end

local function registered(name)
    host.field("Name", name)
    host.field("D.O.B", "24 - 3 - 1989")
    host.field("Social Security", "14011401")
    host.field("Marital Status", "Single")
    host.field("Personal Status", "Self-Employed")
    return nil
end
return {generate=generate, registered=registered}
