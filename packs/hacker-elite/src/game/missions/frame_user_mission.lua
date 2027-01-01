-- SPDX-License-Identifier: GPL-3.0-or-later

return {
    evaluate = function(person, crime, address)
        for i = 0, host.news_count() - 1 do
            if host.news_type(i) == 2 and host.news_target(i) == person then
                if crime == "HACKING" then return "completed" end
                if host.news_related(i) ~= address then return "awaiting-news" end
                local required = crime == "FINANCIAL" and 1 or 3
                for j = 0, host.news_count() - 1 do
                    if host.news_type(j) == required and host.news_target(j) == address then
                        return required == 3 and "completed-destruction" or "completed"
                    end
                end
                return "wrong-crime"
            end
        end
        return "awaiting-news"
    end
}
