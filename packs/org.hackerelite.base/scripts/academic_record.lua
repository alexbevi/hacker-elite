-- SPDX-License-Identifier: GPL-3.0-or-later
-- Raw record values are game data; screen captions belong to the catalog.
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local truncate, compare = host.ext_truncate, host.ext_compare

local function normal(mean, variation)
    local sum, last = 0.0
    local scale = number(0x1p-31)
    for _ = 1, 12 do
        last = add(mul(integer(host.random31()), scale), number(sum))
        sum = host.ext_store_float(last)
    end
    mean, variation = integer(mean), integer(variation)
    local value = add(mul(div(variation, integer(3)), sub(last, integer(6))), mean)
    local low, high = sub(mean, variation), add(mean, variation)
    if compare(value, low) < 0 then value = low end
    if compare(value, high) > 0 then value = high end
    return value
end

local function random(count)
    if count == 0 then
        host.random31()
        return -1
    end
    return host.random(0, count - 1)
end

local function generate(name, age)
    local ability = truncate(normal(50, 50))
    local college, university, other = "None", "None", "None"
    if age >= 16 then
        local subjects = {"Science", "Maths", "Physics", "Biology", "Art", "History ",
                          "Psychology", "Electronics", "Computing", "Media studies", "Sociology"}
        local count = random(ability // 10)
        if count >= 1 then
            local qualifications = {}
            for _ = 1, count do
                local index = random(#subjects) + 1
                local grade = truncate(add(div(normal(100 - ability, 40), integer(15)), integer(1)))
                grade = math.max(0, math.min(6, grade))
                qualifications[#qualifications + 1] = table.remove(subjects, index) .. "      " ..
                    string.sub("ABCDEFG", grade + 1, grade + 1) .. "\n"
            end
            college = table.concat(qualifications)
        end
    end
    if age >= 21 and ability >= 51 then
        local degrees = {"Computing", "Physics", "Electrical Engineering", "Mechanical Engineering",
                         "Software Engineering", "Systems Engineering", "Management",
                         "Artificial Intelligence", "Philosophy", "Media studies"}
        university = degrees[random(#degrees) + 1] .. ", Class " .. ((100 - ability) // 25 + 1)
    end
    if age >= 19 and ability >= 51 then
        local qualifications = {"Diploma in Computing", "IEEE Accreditation", "Certified systems engineer",
                                "Btec in IT", "Systems Engineering diploma"}
        other = qualifications[random(#qualifications) + 1]
    end
    host.field("Name", name)
    host.field("IQ", tostring(ability + 50))
    host.field("College", college)
    host.field("University", university)
    host.field("Other", other)
    return nil
end

local function registered(name)
    host.field("Name", name)
    host.field("IQ", "172")
    host.field("College", "Maths    -   A\nPhysics    -    A\nElectronics    -   A\nComputing    -    A")
    host.field("University", "Computer Science, Class 1")
    host.field("Other", "Registered Uplink Agent")
    return nil
end
return {generate=generate, registered=registered}
