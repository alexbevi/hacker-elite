return {
  duration = function(kind, phase)
    return phase == "arrival" and 1000 or 300
  end,
  activate = function(kind, index, id, selected)
    if selected then
      host.close()
    else
      host.open()
    end
    return nil
  end
}
