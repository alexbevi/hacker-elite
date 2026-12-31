-- SPDX-License-Identifier: GPL-3.0-or-later

local function draft_check(suffix)
  local panel = "logmodifier_editor" .. suffix
  local editor = host.control(panel)
  local fields = {"logmodifier_fromip" .. suffix, "logmodifier_data1" .. suffix, "logmodifier_type" .. suffix}
  local original = {}
  for _, id in ipairs(fields) do
    original[id] = {control = host.control(id), text = host.caption(id)}
  end
  return function()
    assert(host.control(panel) == editor)
    for id, prior in pairs(original) do
      assert(host.control(id) == prior.control and host.caption(id) == prior.text)
    end
  end
end

local function cycle(kind, labels)
  assert(host.caption(kind) == "Connection routed")
  for _, label in ipairs(labels) do
    host.mouse(kind, true)
    host.mouse(kind, false)
    local current = host.caption(kind)
    assert(current == label, "Unexpected log type after cycling: " .. current)
  end
end

local function reload()
  local suffix = " " .. host.instance()
  local panel = "logmodifier_editor" .. suffix
  local source = "logmodifier_fromip" .. suffix
  local submit = "logmodifier_commit" .. suffix
  local kind = "logmodifier_type" .. suffix
  local progress = "logmodifier_progress" .. suffix
  local chrome = host.control(progress)
  local draft_is_intact = draft_check(suffix)

  local function cycle_forward(first, second)
    cycle(kind, {first, second, "Deleted", "Other", "Action", "Connection established",
                 "Connection closed", "Connection opened", "Connection routed"})
    draft_is_intact()
  end

  cycle_forward("Transfer sent", "Transfer received")

  local function reject(manifest, diagnostic)
    host.select_manifest("modifier-layout", manifest)
    host.move(source)
    host.key("F5", false)
    assert(host.modal() and host.contains(host.diagnostic(), diagnostic))
    assert(host.control(progress) == chrome and host.bounds(panel, "w") == 275)
    draft_is_intact()
    host.dismiss()
  end

  reject("invalid", "Incomplete file editor layout")
  reject("missing-route", "Missing file editor caption route or recipe")
  reject("missing-caption-export", "declared export 'caption' is missing")
  reject("incomplete-types", "Incomplete file editor type traversal")
  local caption = host.caption(progress)

  host.select_manifest("modifier-layout", "replacement")
  host.move(source)
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.control(progress) ~= chrome)
  assert(host.caption(progress) == caption)
  draft_is_intact()
  local x, y = host.bounds(panel, "x"), host.bounds(panel, "y")
  assert(host.bounds(panel, "w") == 300 and host.bounds(source, "x") == x + 90)
  assert(host.caption(submit) == "Apply draft")
  assert(host.rgb(x + 4, y + 4) == 0x23365a)
  cycle_forward("Transfer received", "Transfer sent")

  local field_x = host.bounds(source, "x") + host.bounds(source, "w") - 4
  local field_y = host.bounds(source, "y") + 3
  host.mouse(source, true)
  host.mouse(source, false)
  assert(host.rgb(field_x, field_y) == 0x444867, "Expected the active field to cover the panel")

  host.select_manifest("modifier-layout", "panel-over-fields")
  host.key("F5", false)
  assert(host.diagnostic() == "" and not host.modal())
  draft_is_intact()
  assert(host.rgb(field_x, field_y) == 0x23365a, "Expected the panel to cover the field background")
  local before = host.caption(source)
  host.key("End", false)
  host.text_input("8")
  assert(host.caption(source) == before .. "8", "Composition reload lost input focus")
  host.key("Backspace", false)
  draft_is_intact()

  host.select_manifest("modifier-layout", "type-specific-label")
  host.key("F5", false)
  assert(host.diagnostic() == "" and not host.modal())
  draft_is_intact()
  local function extra_label_pixels()
    return host.ink(x + 8, y + 110, 66, 16, 150)
  end
  assert(extra_label_pixels() > 0, "Expected Lua to draw the extra label for this type")
  host.activate(kind)
  assert(extra_label_pixels() == 0, "Lua drew the extra label for another type")
  for _ = 1, 8 do host.activate(kind) end
  draft_is_intact()

  local composed = host.control(progress)
  host.select_manifest("modifier-layout", "editor-text-outside-panel")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "File editor text exceeds the panel"))
  host.dismiss()
  assert(host.control(progress) == composed and extra_label_pixels() > 0)
  draft_is_intact()

  local accepted = host.control(progress)
  host.select_manifest("modifier-layout", "bad-editor-drawing")
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Incomplete file editor drawing"))
  host.dismiss()
  assert(host.control(progress) == accepted and host.rgb(field_x, field_y) == 0x23365a)
  draft_is_intact()
  return nil
end

local function editor_ids()
  local suffix = " " .. host.instance()
  local legacy = {"logmodifier_editor", "logmodifier_fromip", "logmodifier_data1", "logmodifier_type", "logmodifier_commit"}
  local names = {"fixture-editor", "fixture-from", "fixture-data", "fixture-type", "fixture-submit"}
  local controls = {}
  for i, id in ipairs(legacy) do controls[i] = host.control(id .. suffix) end

  local source = legacy[2] .. suffix
  local named_source = names[2] .. suffix
  local before = host.caption(source)
  host.mouse(source, true)
  host.mouse(source, false)
  host.key("End", false)
  host.preedit("preview", 0, 7)

  host.select_manifest("modifier-layout", "named-ids")
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "", host.diagnostic())
  for i, id in ipairs(names) do
    assert(not host.exists(legacy[i] .. suffix) and host.control(id .. suffix) == controls[i])
  end
  host.key("Return", false)
  assert(host.exists(named_source) and host.caption(named_source) == before, "Reload dropped the active preedit")
  host.text_input("8")
  assert(host.caption(named_source) == before .. "8", "Renaming lost the focused field")
  host.key("Backspace", false)

  for manifest, diagnostic in pairs({
    ["duplicate-id"] = "Invalid or duplicate file editor control ID",
    ["window-id-conflict"] = "File editor ID conflicts with a window control",
  }) do
    host.select_manifest("modifier-layout", manifest)
    host.move(named_source)
    host.key("F5", false)
    assert(host.modal() and host.contains(host.diagnostic(), diagnostic), host.diagnostic())
    assert(host.control(named_source) == controls[2] and host.caption(named_source) == before)
    host.dismiss()
  end

  host.select_manifest("modifier-layout", "legacy-ids")
  host.move(named_source)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "", host.diagnostic())
  for i, id in ipairs(legacy) do assert(host.control(id .. suffix) == controls[i]) end
  draft_check(suffix)()
  return nil
end

local function service_assignment()
  local suffix = " " .. host.instance()
  local source = "logmodifier_fromip" .. suffix
  local progress = "logmodifier_progress" .. suffix
  local before = host.caption(source)
  local draft_is_intact = draft_check(suffix)

  local function reload_services(manifest)
    host.select_manifest("modifier-layout", manifest)
    host.move(source)
    host.key("F5", false)
  end

  local function focus_source()
    host.mouse(source, true)
    host.mouse(source, false)
    host.key("End", false)
  end

  reload_services("alternate-services")
  assert(not host.modal() and host.diagnostic() == "", host.diagnostic())
  local chrome = host.control(progress)
  focus_source()
  host.text_input("8")
  draft_is_intact()

  host.show_modal()
  host.activate("logmodifier_close" .. suffix)
  host.tick(0)
  assert(host.modal(), "Alternate frame service lost the modal guard")
  host.dismiss()
  host.tick(0)
  draft_is_intact()

  for _, manifest in ipairs({"invalid-frame-service", "invalid-input-service"}) do
    reload_services(manifest)
    assert(host.modal() and host.contains(host.diagnostic(), "Invalid file tool service assignment"), host.diagnostic())
    assert(host.control(progress) == chrome)
    host.dismiss()
    focus_source()
    host.text_input("8")
    draft_is_intact()
  end

  reload_services("legacy-ids")
  assert(not host.modal() and host.diagnostic() == "", host.diagnostic())
  focus_source()
  host.text_input("8")
  assert(host.caption(source) == before .. "8", "The default input service did not resume delivery")
  host.key("Backspace", false)
  draft_is_intact()

  reload_services("alternate-preparation")
  assert(not host.modal() and host.diagnostic() == "", host.diagnostic())
  local prepared_chrome = host.control(progress)
  focus_source()

  local function check_preparation()
    host.speed(0)
    host.text_input("8")
    assert(host.caption(source) == before, "Input used the old running state")
    host.speed(1)
    host.text_input("8")
    assert(host.caption(source) == before .. "8", "Input used the old paused state")
    host.key("Backspace", false)
    draft_is_intact()
  end

  check_preparation()
  reload_services("invalid-preparation-service")
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid file tool input preparation phase"), host.diagnostic())
  assert(host.control(progress) == prepared_chrome)
  host.dismiss()
  focus_source()
  check_preparation()

  reload_services("legacy-ids")
  assert(not host.modal() and host.diagnostic() == "", host.diagnostic())
  draft_is_intact()
  return nil
end

local function reload_policies()
  local suffix = " " .. host.instance()
  local source = "logmodifier_fromip" .. suffix
  local submit = "logmodifier_commit" .. suffix
  local kind = "logmodifier_type" .. suffix
  local progress = "logmodifier_progress" .. suffix
  local draft_is_intact = draft_check(suffix)

  host.select_manifest("modifier-layout", "reverse-types")
  host.move(source)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  draft_is_intact()
  cycle(kind, {"Connection opened", "Connection closed", "Connection established", "Action", "Other",
               "Deleted", "Transfer sent", "Transfer received", "Connection routed"})
  draft_is_intact()

  local submit_control = host.control(submit)
  host.select_manifest("modifier-layout", "remapped-editor")
  host.down(submit)
  assert(host.pressed(submit))
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  host.mouse(submit, false)
  assert(host.control(submit) == submit_control)
  draft_is_intact()

  host.activate(kind)
  draft_is_intact()

  local accepted = host.control(progress)
  host.select_manifest("modifier-layout", "bad-editor-command")
  host.move(source)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid or repeated file editor command: unknown"))
  assert(host.control(progress) == accepted and host.control(submit) == submit_control)
  host.dismiss()
  draft_is_intact()
  host.activate(submit)
  assert(host.caption(kind) == "Transfer received", "The retained button did not use its accepted command")

  host.select_manifest("modifier-layout", "reverse-types")
  host.move(source)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  host.activate(kind)
  draft_is_intact()

  host.select_manifest("modifier-layout", "rerouted-input")
  host.move(source)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  draft_is_intact()
  host.activate(submit)
  host.tick(1)
  assert(host.caption(kind) == "Transfer received", "Commit control did not run the selected type command")

  host.select_manifest("modifier-layout", "reverse-types")
  host.move(source)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.caption(kind) == "Transfer received", "Reload changed the selected type")
  host.activate(kind)
  draft_is_intact()

  host.select_manifest("modifier-layout", "restricted-input")
  host.move(source)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  host.interact("hover", source)
  host.text_input("rejected")
  host.key("Return", false)
  host.activate(kind)
  host.activate(submit)
  host.tick(1)
  draft_is_intact()
  assert(host.diagnostic() == "")

  local restricted = host.control(progress)
  host.select_manifest("modifier-layout", "bad-input")
  host.move(source)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "declared export 'accept' is missing"))
  assert(host.control(progress) == restricted)
  draft_is_intact()
  host.dismiss()
  host.activate(kind)
  draft_is_intact()

  host.select_manifest("modifier-layout", "replacement")
  host.move(source)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  draft_is_intact()
  local title = "logmodifier_title" .. suffix
  host.activate(progress)
  host.tick(1)
  host.move_at(100, 320)
  assert(host.bounds(title, "x") == 103 and host.bounds(title, "y") == 320)
  draft_is_intact()
  host.release_other(false)

  host.select_manifest("modifier-layout", "fixed-placement")
  host.move(source)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  local pinned_title = host.control(title)
  local pinned_x = host.bounds(title, "x")
  local pinned_y = host.bounds(title, "y")
  host.activate(progress)
  host.tick(1)
  host.move_at(220, 320)
  assert(host.bounds(title, "x") == pinned_x and host.bounds(title, "y") == pinned_y)
  draft_is_intact()
  host.release_other(false)

  host.select_manifest("modifier-layout", "bad-follow")
  host.move(source)
  host.key("F5", false)
  assert(host.modal() and host.diagnostic() ~= "")
  assert(host.control(title) == pinned_title)
  draft_is_intact()
  host.dismiss()
  host.activate(progress)
  host.tick(1)
  host.move_at(350, 320)
  assert(host.bounds(title, "x") == pinned_x and host.bounds(title, "y") == pinned_y)
  host.release_other(false)
  return nil
end

local function keyboard_commit()
  local suffix = " " .. host.instance()
  local panel = "logmodifier_editor" .. suffix
  local data = "logmodifier_data1" .. suffix
  local draft_is_intact = draft_check(suffix)

  host.interact("reset", data)
  host.key("Return", false)
  draft_is_intact()
  host.mouse(data, true)
  host.mouse(data, false)
  host.key("Return", true)
  draft_is_intact()

  host.preedit("preview", 0, 7)
  host.key("Return", false)
  draft_is_intact()
  host.key("Escape", false)
  draft_is_intact()

  host.key("Return", false)
  assert(not host.exists(panel), "Enter did not submit the focused editor")
  assert(host.diagnostic() == "")
  return nil
end

local function visibility()
  local suffix = " " .. host.instance()
  local panel = "logmodifier_editor" .. suffix
  local source = "logmodifier_fromip" .. suffix
  local submit = "logmodifier_commit" .. suffix
  local progress = "logmodifier_progress" .. suffix
  local fields = {source, "logmodifier_data1" .. suffix, "logmodifier_type" .. suffix}
  local original = {}
  for _, id in ipairs(fields) do
    original[id] = host.caption(id)
  end
  local caption = host.caption(progress)
  local editor = host.control(panel)
  local before_visibility = host.control(progress)
  assert(host.bounds(progress, "w") == 120, "An uncommitted draft did not start with a full bar")
  host.select_manifest("modifier-layout", "bad-visibility")
  host.move(source)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Expected a Log Modifier editor visibility decision"))
  assert(host.control(progress) == before_visibility and host.control(panel) == editor)
  for id, text in pairs(original) do
    assert(host.caption(id) == text)
  end
  host.dismiss()

  local old_submit = host.control(submit)
  host.select_manifest("modifier-layout", "hidden-editor")
  host.move(source)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(not host.exists(panel) and not host.exists(source) and not host.exists(submit))
  host.activate_retired(old_submit)
  host.tick(1)
  assert(not host.exists(panel) and host.caption(progress) == caption)

  host.select_manifest("modifier-layout", "replacement")
  host.move(progress)
  host.key("F5", false)
  host.tick(1)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.control(panel) ~= editor and host.caption(submit) == "Apply draft")
  host.activate_retired(old_submit)
  host.tick(1)
  assert(host.exists(panel) and host.diagnostic() == "")
  for id, text in pairs(original) do
    assert(host.caption(id) == text, "The reopened editor lost a draft field")
  end
  return nil
end

local function opening()
  local progress = "logmodifier_progress " .. host.instance()
  assert(host.bounds(progress, "w") == 120 and host.caption(progress) == "Select a log")
  return nil
end

local function target_denied()
  assert(not host.exists("logmodifier_editor " .. host.instance()))
  assert(not host.modal() and host.diagnostic() == "")
  return opening()
end

local function advance_partial_work()
  host.tick(1)
  for _ = 1, 3 do
    if host.completed() > 0 then break end
    host.tick(100)
  end
  assert(host.completed() > 0 and host.completed() < 50, "The draft did not remain in partial work")
end

local function working()
  local progress = "logmodifier_progress " .. host.instance()
  advance_partial_work()
  assert(host.caption(progress) == "Applying draft")
  assert(host.bounds(progress, "w") == 0, "The replacement did not retain the empty bar during work")
  return nil
end

local function default_working()
  local progress = "logmodifier_progress " .. host.instance()
  advance_partial_work()
  local width = host.bounds(progress, "w")
  assert(width > 0 and width < 120, "The default bar did not reflect partial work")
  return nil
end

local function finished()
  local progress = "logmodifier_progress " .. host.instance()
  assert(host.completed() == 50 and host.bounds(progress, "w") == 120, "Completion did not fill the bar")
  return nil
end

local function retired()
  local suffix = " " .. host.instance()
  local progress = "logmodifier_progress" .. suffix
  local close = "logmodifier_close" .. suffix
  assert(host.exists(progress) and host.exists(close))
  host.tick(100)
  assert(not host.exists(progress) and not host.exists(close), "Modifier survived the next visible update")
  return nil
end

local function retained()
  local suffix = " " .. host.instance()
  local progress = "logmodifier_progress" .. suffix
  local close = "logmodifier_close" .. suffix
  local control = host.control(progress)
  for _ = 1, 2 do
    host.tick(100)
    assert(host.control(progress) == control and host.caption(progress) == "Finished")
  end
  host.mouse(close, true)
  host.mouse(close, false)
  host.tick(1)
  assert(not host.exists(progress) and not host.exists(close), "Close retained the finished window")
  return nil
end

return {
  reload = reload,
  editor_ids = editor_ids,
  service_assignment = service_assignment,
  reload_policies = reload_policies,
  keyboard_commit = keyboard_commit,
  opening = opening,
  target_denied = target_denied,
  visibility = visibility,
  working = working,
  default_working = default_working,
  finished = finished,
  retired = retired,
  retained = retained,
}
