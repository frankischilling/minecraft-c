"""Typed admission of genuine original Falling Sand renderer observations."""

import copy
import hashlib
import json
from pathlib import Path
import re

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
ARCHIVE_SHA256 = "af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c"
SCOPE = (
    "Twenty-four prepared original CV/GN calls in four fresh Windows hidden-Pbuffer VMs; "
    "twelve completed real draws, twelve actual Java failure prefixes, passive pre-draw "
    "words and GL order; no full RenderGlobal frame, raster or gameplay qualification."
)
ORIGINAL = (
    "FallingObservation.java", "FallingJdi.java", "capture_reference.py", "profiles.tsv",
    "class-names.txt", "source-pins.json",
)
PROCESSING = ("packet.py", "export_reference.py", "compare.py")
SUPPORT = (
    "tests/reference/client/controller/capture.py",
    "tests/reference/entity/player/classfile.py",
    "tests/reference/entity/player/ConstructorJson.java",
)


def need(condition, message):
    if not condition:
        raise ValueError(message)


def unique_pairs(pairs):
    result = {}
    for name, value in pairs:
        need(name not in result, "duplicate JSON key")
        result[name] = value
    return result


def invalid_constant(value):
    raise ValueError("nonfinite JSON constant " + value)


def loads(text):
    return json.loads(text, object_pairs_hook=unique_pairs, parse_constant=invalid_constant)


def exact(left, right):
    if type(left) is not type(right):
        return False
    if isinstance(left, dict):
        return left.keys() == right.keys() and all(exact(left[key], right[key]) for key in left)
    if isinstance(left, list):
        return len(left) == len(right) and all(exact(a, b) for a, b in zip(left, right))
    return left == right


def digest(path):
    path = Path(path)
    need(path.stat().st_size <= 32 * 1024 * 1024, "bounded evidence file")
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load(path):
    digest(path)
    return loads(Path(path).read_text(encoding="utf-8"))


def integer(value):
    return type(value) is int and -(1 << 31) <= value < 1 << 31


def word(value, digits):
    return type(value) is str and re.fullmatch("[0-9a-f]{" + str(digits) + "}", value) is not None


def profiles():
    rows = [[int(value) for value in line.split(" ")]
            for line in (HERE / "profiles.tsv").read_text(encoding="ascii").splitlines()]
    need(len(rows) == 24, "complete profile inventory")
    for index, row in enumerate(rows):
        need(len(row) == 20 and row[0] == index and all(integer(value) for value in row),
             "literal ordered profile")
    return rows


def primitive_fields(owner, value, pins):
    fields = {
        field["name"]: field["descriptor"] for field in pins["classes"][owner]["fields"]
        if not field["access"] & 8 and field["descriptor"] in ("Z", "I", "F", "D", "J")
    }
    need(type(value) is dict and value.keys() == fields.keys(), "complete primitive " + owner)
    for name, descriptor in fields.items():
        actual = value[name]
        if descriptor == "Z":
            valid = type(actual) is bool
        elif descriptor == "I":
            valid = integer(actual)
        elif descriptor == "J":
            valid = type(actual) is int and -(1 << 63) <= actual < 1 << 63
        else:
            valid = word(actual, 8 if descriptor == "F" else 16)
        need(valid, "actual primitive type " + owner + "." + name)


def geometry(value, pins):
    need(type(value) is dict and set(value) == {"cv", "nw", "bounds", "words"},
         "closed observed geometry")
    primitive_fields("cv", value["cv"], pins)
    primitive_fields("nw", value["nw"], pins)
    bounds = value["bounds"]
    need(type(bounds) is list and len(bounds) == 6 and all(word(item, 16) for item in bounds),
         "six actual retained Block bounds")
    words = value["words"]
    need(type(words) is list and len(words) in (4, 288) and all(word(item, 8) for item in words),
         "complete declared actual NW words")


def random_state(value):
    need(type(value) is list and len(value) == 3 and word(value[0], 16)
         and int(value[0], 16) < 1 << 48 and type(value[1]) is bool and word(value[2], 16),
         "complete actual Random seed/cache")


def gl_state(value):
    fields = {"modelview", "matrix_mode", "modelview_depth", "lighting", "shader", "color",
              "texture_enabled"}
    need(type(value) is dict and set(value) == fields, "closed actual GL observation")
    for name, count in (("modelview", 16), ("color", 4)):
        values = value[name]
        need(type(values) is list and len(values) == count
             and all(word(item, 8) for item in values), "actual GL float words " + name)
    for name in ("matrix_mode", "modelview_depth", "shader"):
        need(integer(value[name]), "actual GL integer " + name)
    for name in ("lighting", "texture_enabled"):
        need(type(value[name]) is bool, "actual GL Boolean " + name)


def state(value, pins):
    fields = {"cv", "nw", "bounds", "words", "backing_length", "cv_present", "world_random",
              "actor_random", "world_events", "gl"}
    need(type(value) is dict and set(value) == fields, "closed original renderer state")
    geometry({name: value[name] for name in ("cv", "nw", "bounds", "words")}, pins)
    need(type(value["backing_length"]) is int and value["backing_length"] in (4, 2097152),
         "actual constructor or declared short backing")
    need(len(value["words"]) == min(288, value["backing_length"]), "actual full observed extent")
    need(type(value["cv_present"]) is bool, "actual private CV receiver presence")
    need(integer(value["world_events"]), "actual WorldAccess callback count")
    random_state(value["world_random"])
    random_state(value["actor_random"])
    gl_state(value["gl"])


def raw_rows(rows, pins):
    need(type(rows) is list and len(rows) == 24, "complete original call inventory")
    for index, (row, profile) in enumerate(zip(rows, profiles())):
        fields = {"schema", "case", "input", "returned", "exception", "exception_message",
                  "exception_frames", "before", "after", "gl_error"}
        need(type(row) is dict and set(row) == fields and row["schema"] == "FALLING_DRAW_RAW_V1",
             "closed raw original row")
        need(type(row["case"]) is int and row["case"] == index and exact(row["input"], profile),
             "actual original call identity")
        need(type(row["returned"]) is bool and type(row["exception"]) is str
             and row["returned"] == (row["exception"] == "NONE"), "actual source outcome")
        need(row["exception_message"] is None or type(row["exception_message"]) is str,
             "retained original exception text")
        frames = row["exception_frames"]
        need(type(frames) is list and all(type(frame) is str for frame in frames)
             and (len(frames) == 0) == row["returned"], "retained actual Java stack")
        need(type(row["gl_error"]) is int and row["gl_error"] == 0, "actual GL completed cleanly")
        state(row["before"], pins)
        state(row["after"], pins)
        for name in ("world_random", "actor_random"):
            need(exact(row["before"][name], row["after"][name]), "no actual source Random draw")
        need(row["before"]["world_events"] == row["after"]["world_events"] == 0,
             "actual WorldAccess has no callback during renderer call")
    need(sum(row["returned"] for row in rows) == 12, "twelve real returned draws")
    return rows


def site_key(value):
    return value["class"], value["method"], value["descriptor"]


def site(value):
    fields = {"class", "method", "descriptor", "pc"}
    need(type(value) is dict and set(value) == fields, "closed actual source location")
    need(all(type(value[name]) is str for name in ("class", "method", "descriptor"))
         and type(value["pc"]) is int and value["pc"] >= 0, "typed actual source location")


def code_records(codes, pins):
    need(type(codes) is list, "actual executing Code inventory")
    seen = set()
    for record in codes:
        fields = {"event", "class", "method", "descriptor", "bytes", "sha256"}
        need(type(record) is dict and set(record) == fields and record["event"] == "code",
             "closed live Code receipt")
        identity = record["class"], record["method"], record["descriptor"]
        need(identity not in seen and identity[0] in pins["classes"], "unique original Code owner")
        seen.add(identity)
        method = next((method for method in pins["classes"][identity[0]]["methods"]
                       if (method["name"], method["descriptor"]) == identity[1:]), None)
        need(method is not None and type(record["bytes"]) is int
             and record["bytes"] == method["code_length"]
             and record["sha256"] == method["code_sha256"], "actual executing original Code")
    required = {
        ("gn", "a", "(Lju;DDDFF)V"), ("gn", "a", "(Lsn;DDDFF)V"),
        ("cv", "a", "(Luu;Lfd;III)V"), ("nw", "a", "()V"),
        ("nw", "b", "()V"), ("nw", "a", "(DDD)V"),
        ("uu", "d", "(Lxp;III)F"), ("uu", "a", "(I)I"),
        ("bw", "a", "(Ljava/lang/String;)V"), ("ju", "k", "()Lfd;"),
    }
    need(required <= seen, "all qualified renderer/geometry/texture/draw methods pinned live")


def trace(observed, row, pins):
    need(type(observed) is dict and set(observed) == {"event", "case", "events"}
         and observed["event"] == "call" and type(observed["case"]) is int
         and observed["case"] == row["case"], "actual complete passive profile")
    events = observed["events"]
    need(type(events) is list and 0 < len(events) < 8192, "bounded original call events")
    values = []
    for index, wrapped in enumerate(events):
        need(type(wrapped) is dict and set(wrapped) == {"sequence", "value"}
             and type(wrapped["sequence"]) is int and wrapped["sequence"] == index,
             "actual passive event order")
        event = wrapped["value"]
        need(type(event) is dict and event.get("kind") in
             ("ENTRY", "RETURN", "GL_ENTRY", "GL_RETURN", "EXCEPTION"), "actual event kind")
        site(event["site"])
        kind = event["kind"]
        fields = {"kind", "site", "result"} if kind.endswith("RETURN") else (
            {"kind", "site", "class", "frames", "catch"} if kind == "EXCEPTION" else
            {"kind", "site", "receiver", "arguments"}
        )
        if "geometry" in event:
            fields |= {"geometry", "frames"}
            need(kind == "ENTRY" and site_key(event["site"]) == ("nw", "a", "()V"),
                 "actual draw-entry observation frontier")
            geometry(event["geometry"], pins)
            need(event["geometry"]["nw"]["h"] == 36
                 and event["geometry"]["nw"]["p"] == 24
                 and event["geometry"]["nw"]["o"] == 288
                 and event["geometry"]["nw"]["w"] is True, "actual pre-draw batch state")
        need(set(event) == fields, "closed passive event")
        if kind in ("ENTRY", "GL_ENTRY"):
            need(type(event["arguments"]) is list, "actual source arguments")
        if "frames" in event:
            need(type(event["frames"]) is list and len(event["frames"]) < 64,
                 "bounded actual source stack")
            for frame in event["frames"]:
                site(frame)
        if kind == "EXCEPTION":
            need(event["class"] == row["exception"], "actual thrown exception class")
            if event["catch"] is not None:
                site(event["catch"])
        values.append(event)
    entry = row["input"][1]
    root = ("cv", "a", "(Luu;Lfd;III)V") if entry == 0 else (
        "gn", "a", "(Lju;DDDFF)V" if entry == 1 else "(Lsn;DDDFF)V"
    )
    root_entries = [index for index, event in enumerate(values)
                    if event["kind"] == "ENTRY" and site_key(event["site"]) == root]
    need(len(root_entries) == 1, "actual selected renderer entry")
    before_entry = values[:root_entries[0]]
    if before_entry:
        need(entry == 0 and len(before_entry) == 6,
             "only three authored floor arguments precede direct CV entry")
        for event in before_entry:
            need(event["kind"] in ("ENTRY", "RETURN")
                 and site_key(event["site"]) == ("in", "b", "(D)I"),
                 "actual original floor operand preparation")
    failures = [event for event in values if event["kind"] == "EXCEPTION"]
    draws = [event for event in values if "geometry" in event]
    need(len(failures) == (0 if row["returned"] else 1), "actual interruption inventory")
    need(len(draws) == (1 if row["returned"] else 0), "only actual completed draws have draw words")
    if row["returned"]:
        need(values[-1]["kind"] == "RETURN" and site_key(values[-1]["site"]) == root,
             "actual selected renderer returned after draw")
        for name in ("cv", "bounds", "words"):
            need(exact(draws[0]["geometry"][name], row["after"][name]),
                 "ordinary completed source retains actual pre-draw " + name)
        need(row["after"]["nw"]["w"] is False, "original draw actually closed the batch")
        draw_calls = [event for event in values if event["kind"] == "GL_ENTRY"
                      and event["site"]["method"] == "glDrawArrays"]
        need(len(draw_calls) == 1 and exact(draw_calls[0]["arguments"], [4, 0, 36]),
             "one actual original triangle draw")
    return values


def project(row, observed, pins):
    events = trace(observed, row, pins)
    draws = [event for event in events if "geometry" in event]
    if draws:
        emitted = draws[0]["geometry"]
        prefix = None
    else:
        emitted = {name: row["after"][name] for name in ("cv", "nw", "bounds", "words")}
        failure = next(event for event in events if event["kind"] == "EXCEPTION")
        prefix = [frame for frame in failure["frames"] if frame["class"] in pins["classes"]]
        need(prefix, "actual original failure caller prefix")
    return {
        "case": row["case"], "input": copy.deepcopy(row["input"]),
        "returned": row["returned"], "exception": row["exception"],
        "source_prefix": copy.deepcopy(prefix), "geometry": copy.deepcopy(emitted),
    }


def receipt(value):
    need(value["schema"] == "FALLING_DRAW_PRIVATE_CAPTURE_V1"
         and value["status"] == "PASS_ORIGINAL_FALLING_DRAW"
         and type(value["profiles"]) is int and value["profiles"] == 24
         and type(value["calls_per_vm"]) is int and value["calls_per_vm"] == 24,
         "complete successful original capture")
    need(value["vm_modes"] == ["ordinary-interpreter", "JDI-interpreter",
                               "ordinary-default", "JDI-default"], "four fresh VM roles")
    need(exact(value["input_before_sha256"], value["input_after_sha256"]),
         "all executed inputs unchanged")
    need(exact(value["helper_before_sha256"], value["helper_after_sha256"]),
         "all authored helper classes unchanged")
    for role in ("ordinary", "debugger"):
        need(type(value[role]) is list and len(value[role]) == 2, "two actual target roles")
        for process in value[role]:
            need(type(process["exit"]) is int and process["exit"] == 0
                 and process["timed_out"] is False and process["pipe_capture_complete"] is True
                 and process["reader_errors"] == {} and process["output_overflow"] is False,
                 "complete bounded process receipts")


def filename(path):
    return str(path).replace(chr(92), "/").rsplit("/", 1)[-1]


def executed_source(captured, name, expected):
    matches = [value for path, value in captured["input_before_sha256"].items()
               if filename(path) == filename(name)]
    need(len(matches) == 1 and matches[0] == expected, "actually executed source " + name)


def read():
    proof = load(HERE / "provenance.json")
    fields = {"schema", "scope", "archive_sha256", "original_sources", "processing_sources",
              "support_sources", "finite_sha256", "capture_sha256", "raw_output_sha256"}
    need(type(proof) is dict and set(proof) == fields
         and proof["schema"] == "FALLING_DRAW_PROVENANCE_V1" and proof["scope"] == SCOPE
         and proof["archive_sha256"] == ARCHIVE_SHA256, "closed original renderer provenance")
    for field, names, root in (("original_sources", ORIGINAL, HERE),
                               ("processing_sources", PROCESSING, HERE),
                               ("support_sources", SUPPORT, ROOT)):
        need(type(proof[field]) is dict and set(proof[field]) == set(names),
             "closed source inventory " + field)
        for name, expected in proof[field].items():
            need(digest(root / name) == expected, "actual bound source " + name)
    need(digest(HERE / "finite.json") == proof["finite_sha256"], "actual finite hash")
    need(digest(HERE / "capture-receipt.json") == proof["capture_sha256"], "actual capture hash")
    captured = load(HERE / "capture-receipt.json")
    receipt(captured)
    for field in ("original_sources", "support_sources"):
        for name, expected in proof[field].items():
            executed_source(captured, name, expected)
    need(ARCHIVE_SHA256 in captured["input_before_sha256"].values(), "actual original JAR input")
    pins = load(HERE / "source-pins.json")
    need(pins["archive"]["sha256"] == ARCHIVE_SHA256, "original class inventory")
    finite = load(HERE / "finite.json")
    need(type(finite) is dict and set(finite) ==
         {"schema", "scope", "rows", "raw_runs", "traces", "code_runs"}
         and finite["schema"] == "FALLING_DRAW_FINITE_V1" and finite["scope"] == SCOPE,
         "closed finite renderer packet")
    for name, count in (("raw_runs", 4), ("traces", 2), ("code_runs", 2)):
        need(type(finite[name]) is list and len(finite[name]) == count, "complete VM inventory")
    for index in range(2):
        code_records(finite["code_runs"][index], pins)
        traces = finite["traces"][index]
        need(type(traces) is list and len(traces) == 24, "complete passive trace inventory")
        for rows in finite["raw_runs"][index * 2:index * 2 + 2]:
            raw_rows(rows, pins)
            selected = [project(row, observed, pins) for row, observed in zip(rows, traces)]
            need(exact(selected, finite["rows"]), "all four actual original projections agree")
    return finite


def difference(left, right, path=""):
    if type(left) is not type(right):
        return path + ": type"
    if isinstance(left, dict):
        if left.keys() != right.keys():
            return path + ": keys"
        for name in left:
            found = difference(left[name], right[name], path + "/" + name)
            if found:
                return found
    elif isinstance(left, list):
        if len(left) != len(right):
            return path + ": length"
        for index, (expected, actual) in enumerate(zip(left, right)):
            found = difference(expected, actual, path + "/" + str(index))
            if found:
                return found
    elif left != right:
        return path + ": " + repr(left) + " != " + repr(right)
    return None


def paired_state(original):
    names = ("cv", "nw", "bounds", "words", "backing_length", "cv_present")
    selected = {name: copy.deepcopy(original[name]) for name in names}
    selected["gl"] = {name: copy.deepcopy(value) for name, value in original["gl"].items()
                      if name != "shader"}
    return selected


def native_state(actual, original, label):
    fields = {"cv", "nw", "bounds", "words", "backing_length", "cv_present", "gl",
              "backend_shader"}
    need(type(actual) is dict and set(actual) == fields, "closed actual native state " + label)
    need(integer(actual["backend_shader"]) and actual["backend_shader"] >= 0,
         "actual unpaired host shader program")
    selected = {name: value for name, value in actual.items() if name != "backend_shader"}
    mismatch = difference(paired_state(original), selected, label)
    need(mismatch is None, "Falling Sand native state " + str(mismatch))


def site_array(location):
    return [location[name] for name in ("class", "method", "descriptor", "pc")]


def native_milestones(finite, index, actual):
    need(actual["randoms_unchanged"] is True, "actual native Random continuation check")
    need(exact(actual["input"], finite["raw_runs"][0][index]["input"]),
         "actual native profile input")
    for name in ("gn_site", "gn_parent", "graphics_site"):
        location = actual[name]
        need(location is None or type(location) is list and len(location) == 4
             and all(type(value) is str for value in location[:3])
             and type(location[3]) is int and location[3] >= 0, "typed native milestone " + name)
    need(type(actual["cv_frames"]) is list, "actual retained native CV stack")
    if index == 16:
        return
    source = finite["raw_runs"][0][index]
    events = [wrapped["value"] for wrapped in finite["traces"][0][index]["events"]]
    entry = source["input"][1]
    if source["returned"]:
        need(actual["cv_frames"] == [], "successful native CV frames actually popped")
        if entry == 0:
            need(actual["gn_site"] is None and actual["gn_parent"] is None,
                 "direct CV has no GN invocation")
        else:
            typed = next(event["site"] for event in reversed(events)
                         if event["kind"] == "RETURN"
                         and site_key(event["site"]) == ("gn", "a", "(Lju;DDDFF)V"))
            need(exact(actual["gn_site"], site_array(typed)), "actual returned typed GN site")
            if entry == 2:
                draw = next(event for event in events if "geometry" in event)
                parent = next(frame for frame in draw["frames"]
                              if site_key(frame) == ("gn", "a", "(Lsn;DDDFF)V"))
                need(exact(actual["gn_parent"], site_array(parent)),
                     "actual native bridge caller milestone")
            else:
                need(actual["gn_parent"] is None, "typed GN has no bridge caller")
        return
    prefix = finite["rows"][index]["source_prefix"]
    expected_cv = [site_array(frame) for frame in prefix if frame["class"] in ("cv", "uu")]
    need(exact(actual["cv_frames"], expected_cv),
         "actual interrupted native CV/UU frames at case " + str(index))
    expected_gn = [site_array(frame) for frame in prefix if frame["class"] == "gn"]
    inherited_bw = [site_array(frame) for frame in prefix if frame["class"] == "bw"]
    if inherited_bw:
        need(exact(actual["gn_site"], inherited_bw[0]), "actual inherited BW failure site")
        need(expected_gn and exact(actual["gn_parent"], expected_gn[0]),
             "actual GN caller of inherited BW at case " + str(index)
             + ": expected " + repr(expected_gn[0]) + ", got " + repr(actual["gn_parent"]))
    elif expected_gn:
        need(exact(actual["gn_site"], expected_gn[0]), "actual interrupted native GN site")
        expected_parent = expected_gn[1] if len(expected_gn) > 1 else None
        need(exact(actual["gn_parent"], expected_parent), "actual interrupted GN caller")
    else:
        need(actual["gn_site"] is None and actual["gn_parent"] is None,
             "direct interrupted CV has no GN milestone")
    expected_graphics = [site_array(frame) for frame in prefix if frame["class"] == "nw"]
    if expected_graphics:
        need(actual["graphics_site"] in expected_graphics, "actual interrupted NW child milestone")
    else:
        need(actual["graphics_site"] is None, "no actual NW failure milestone")


def compare_native(finite, native):
    need(type(native) is list and len(native) == 24, "all native rows including unpaired control")
    fields = {"case", "unpaired_native_extent_control", "before", "returned", "exception",
              "after", "batches", "batch_bad", "batch_words", "retired_prefix_preserved",
              "input", "randoms_unchanged", "gn_site", "gn_parent", "cv_frames", "graphics_site"}
    paired = 0
    for index, (source, actual) in enumerate(zip(finite["raw_runs"][0], native)):
        need(type(actual) is dict and set(actual) == fields, "closed native renderer row")
        need(type(actual["case"]) is int and actual["case"] == index, "actual native row identity")
        need(type(actual["unpaired_native_extent_control"]) is bool
             and actual["unpaired_native_extent_control"] == (index == 16),
             "only the explicitly unpaired native extent control")
        need(type(actual["returned"]) is bool and type(actual["exception"]) is str,
             "actual native outcome types")
        need(type(actual["batches"]) is int and actual["batches"] >= 0
             and actual["batch_bad"] is False, "actual checked native batch inventory")
        need(type(actual["batch_words"]) is list
             and all(word(value, 8) for value in actual["batch_words"]),
             "actual native emitted words")
        need(actual["retired_prefix_preserved"] is True, "actual native cleanup preserves prefix")
        native_milestones(finite, index, actual)
        if index == 16:
            pins = load(HERE / "source-pins.json")
            for name in ("before", "after"):
                observed = actual[name]
                state_fields = {"cv", "nw", "bounds", "words", "backing_length", "cv_present",
                                "gl", "backend_shader"}
                need(type(observed) is dict and set(observed) == state_fields,
                     "closed independent native extent-control state")
                geometry({field: observed[field] for field in ("cv", "nw", "bounds", "words")},
                         pins)
                need(type(observed["backing_length"]) is int
                     and observed["backing_length"] == 2097152
                     and observed["nw"]["B"] == 4
                     and type(observed["cv_present"]) is bool,
                     "independent native control retains the genuine full backing")
                native_gl = dict(observed["gl"])
                need("shader" not in native_gl, "unpaired backend program stays separate")
                native_gl["shader"] = observed["backend_shader"]
                gl_state(native_gl)
            continue
        need(exact(actual["returned"], source["returned"])
             and actual["exception"] == source["exception"], "actual native source outcome")
        native_state(actual["before"], source["before"], str(index) + "/before")
        native_state(actual["after"], source["after"], str(index) + "/after")
        need(actual["batches"] == (1 if source["returned"] else 0),
             "only actual completed source calls draw")
        expected_words = finite["rows"][index]["geometry"]["words"] if source["returned"] else []
        need(exact(actual["batch_words"], expected_words), "all actual source/native batch words")
        paired += 1
    need(paired == 23, "exactly twenty-three paired native calls")
    return paired
