local function kind(value)
  assert(value == "person" or value == "agent" or value == "mailbox")
end
return {
  preserve_history = function() return true end,
  create = function(value)
    kind(value)
    host.connection(0, 0)
    if value == "person" then host.hop(host.local_host()) end
    return nil
  end,
  prepare = function(value)
    kind(value)
    return nil
  end
}
