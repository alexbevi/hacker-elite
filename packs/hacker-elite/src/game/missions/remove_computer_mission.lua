-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    evaluate = function(address)
        for i = 0, host.news_count() - 1 do
            local kind = host.news_type(i)
            if (kind == 6 or kind == 5) and host.news_target(i) == address then
                return kind == 6 and "completed" or "partial"
            end
        end
        return "awaiting-news"
    end
}
