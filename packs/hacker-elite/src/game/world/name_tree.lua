-- SPDX-License-Identifier: GPL-3.0-or-later

local function preorder_from_sorted(sorted)
    local stack, root = {}, nil

    -- The sorted keys give the tree's in-order traversal. Earlier insertions are ancestors.
    for _, index in ipairs(sorted) do
        local node = {index = index}
        while #stack > 0 and stack[#stack].index > index do
            node.left = table.remove(stack)
        end
        local parent = stack[#stack]
        if parent then parent.right = node else root = node end
        stack[#stack + 1] = node
    end

    local result = {}
    local function visit(node)
        if not node then return end
        result[#result + 1] = node.index
        visit(node.left)
        visit(node.right)
    end
    visit(root)
    return result
end

local function preorder(count, compare)
    local sorted = {}
    for index = 1, count do sorted[index] = index end
    table.sort(sorted, function(a, b)
        local relative = compare(a, b)
        return relative < 0 or (relative == 0 and a > b)
    end)
    return preorder_from_sorted(sorted)
end

local function visit(count, compare, accept)
    for _, index in ipairs(preorder(count, compare)) do
        accept(index)
    end
end

return {preorder = preorder, preorder_from_sorted = preorder_from_sorted, visit = visit}
