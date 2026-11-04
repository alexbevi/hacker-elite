return {
  choose = function()
    local date = host.date(2010, 2, 24, 0, 0, 0)
    local target = host.date(2010, 3, 24, 0, 0, 0)
    repeat
      local hours = host.random(-6, 5)
      local minutes = host.random(0, 59)
      date = date + 86400 + hours * 3600 + minutes * 60
    until date >= target
    return date
  end
}
