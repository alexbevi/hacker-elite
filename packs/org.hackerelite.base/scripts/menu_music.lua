local tracks = {
  "music/bluevalley.uni", "music/serenity.uni", "music/mystique.uni",
  "music/a94final.uni", "music/symphonic.uni", "music/myst2.uni"
}
local requested, enabled, index = false, true, 0
return {
  request = function() requested = true; return nil end,
  enabled = function(value)
    if enabled == value then return nil end
    enabled = value
    if not enabled then
      host.music_stop()
      index = 0
    end
    return nil
  end,
  update = function(ready, finished)
    if not requested or not enabled or not ready or not finished then return nil end
    index = index % #tracks + 1
    -- Native player volume 20 truncates to 85 on the 0..128 mixer scale.
    host.music_start(tracks[index], 85 / 128, true)
    return nil
  end
}
