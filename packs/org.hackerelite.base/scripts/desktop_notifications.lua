return {
  arrive = function(kind, index, id)
    host.play_sound("sounds/newmail.wav", 0.25)
    return nil
  end,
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
