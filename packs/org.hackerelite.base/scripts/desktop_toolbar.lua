return {
  duration = function(index)
    return 200 + index * 100
  end,
  activate = function(action, selected)
    if action ~= "software" and action == selected then
      host.navigate("none")
    else
      host.navigate(action)
    end
    return nil
  end
}
