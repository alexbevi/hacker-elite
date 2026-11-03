return {
  activate = function(name)
    host.request_load(name)
    return nil
  end
}
