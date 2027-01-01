-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    evaluate = function(person)
        for i = 0, host.news_count() - 1 do
            if host.news_type(i) == 2 and host.news_target(i) == person then
                return "completed"
            end
        end
        return "awaiting-news"
    end
}
