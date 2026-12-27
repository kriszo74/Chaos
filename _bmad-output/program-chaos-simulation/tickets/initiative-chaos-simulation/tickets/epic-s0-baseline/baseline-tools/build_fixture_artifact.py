#!/usr/bin/env python3
"""Derive independent S0 frame/role/input expectations and compare actual Qt traces."""
import json, math, sys, hashlib, pathlib

FRAMES = [0, 1, 2, 30, 59, 60, 61, 119, 120, 121, 299, 300, 301, 599, 600]
AVS = [0, 0.5, 1, 2, 7.25]
LEVELS = [1, 2, 5, 10]
FLAGS = [(False, False), (False, True), (True, False), (True, True)]

def r15(x):
    # Remove binary noise while keeping well beyond 1e-9 precision.
    return round(float(x), 12)

def emitted_count(frame, level):
    if frame <= 0:
        return 0
    return (level * frame + 59) // 60

def wave_rows(frame, level):
    rows = []
    for k in range(emitted_count(frame, level)):
        if 60 * k >= level * frame:
            continue
        emission_time = k / level
        radius = frame / 60.0 - emission_time
        if radius <= 0.0:
            continue
        rows.append(k)
    return rows

def frame_row(frame, av, level):
    t = frame / 60.0
    ks = wave_rows(frame, level)
    waves = []
    for k in ks:
        e = k / level
        waves.append({
            "k": k,
            "emission_time": r15(e),
            "center_x": r15(av * e),
            "radius": r15(t - e),
        })
    return {
        "frame": frame,
        "av": av,
        "resolution": level,
        "source_x": r15(av * t),
        "emitted_positive_radius": len(waves),
        "waves": waves,
    }

def classify(frame, level, alternating, complementary):
    # Source role: frame/60 integer phase; alternating toggles phase each completed unit.
    if alternating and (frame // 60) % 2 == 1:
        source = "Paired"
    else:
        source = "Chosen"
    roles = []
    for k in wave_rows(frame, level):
        if not alternating:
            role = "Chosen"
        elif complementary:
            role = "Chosen" if (k // level) % 2 == 0 else "Paired"
        else:
            role = "Hidden" if ((k // level) % 2 == 1 and k % level != 0) else "Chosen"
        roles.append(role)
    counts = {"Chosen": roles.count("Chosen"), "Paired": roles.count("Paired"), "Hidden": roles.count("Hidden")}
    return {
        "frame": frame,
        "resolution": level,
        "alternating": alternating,
        "complementary_display": complementary,
        "source_role": source,
        "shell_roles": roles,
        "counts": counts,
    }

# ---- independent quaternion/camera math (Hamilton convention; degrees in API) ----
def qmul(a, b):
    aw, ax, ay, az = a
    bw, bx, by, bz = b
    return (
        aw*bw - ax*bx - ay*by - az*bz,
        aw*bx + ax*bw + ay*bz - az*by,
        aw*by - ax*bz + ay*bw + az*bx,
        aw*bz + ax*by - ay*bx + az*bw,
    )

def qnorm(q):
    n = math.sqrt(sum(c*c for c in q))
    return tuple(c/n for c in q) if n else (1.0, 0.0, 0.0, 0.0)

def q_from_axis_angle(axis, angle_deg):
    n = math.sqrt(sum(c*c for c in axis))
    if n == 0:
        return (1.0, 0.0, 0.0, 0.0)
    u = tuple(c/n for c in axis)
    half = math.radians(angle_deg) / 2.0
    s = math.sin(half)
    return (math.cos(half), u[0]*s, u[1]*s, u[2]*s)

def q_rotate(q, v):
    qw, qx, qy, qz = q
    p = (0.0, v[0], v[1], v[2])
    conj = (qw, -qx, -qy, -qz)
    r = qmul(qmul(q, p), conj)
    return (r[1], r[2], r[3])

def camera_state(q):
    axis_x = q_rotate(q, (1.0, 0.0, 0.0))
    axis_y = q_rotate(q, (0.0, 1.0, 0.0))
    axis_z = q_rotate(q, (0.0, 0.0, 1.0))
    # eye = inverse(T * R) * origin = R^T * (0,0,10)
    conj = (q[0], -q[1], -q[2], -q[3])
    eye = q_rotate(conj, (0.0, 0.0, 10.0))
    return {
        "origin_view": [0.0, 0.0, -10.0],
        "eye": [r15(c) for c in eye],
        "axis_x": [r15(c) for c in axis_x],
        "axis_y": [r15(c) for c in axis_y],
        "axis_z": [r15(c) for c in axis_z],
    }

def apply_move(q, delta):
    dx, dy = delta
    axis = (dy, dx, 0.0)
    length = math.sqrt(axis[0]**2 + axis[1]**2)
    rotation = q_from_axis_angle(axis, 0.5 * length)
    return qnorm(qmul(rotation, q))

def v_sub(a, b):
    return [a[i] - b[i] for i in range(len(a))]

def max_abs(vals):
    return max((abs(x) for x in vals), default=0.0)

# ---- compare helpers ----
def cmp_vec(actual, expected, tol, label, errors):
    if actual is None:
        errors.append(f"{label}: missing actual")
        return
    d = max_abs(v_sub(actual, expected))
    if d > tol:
        errors.append(f"{label}: max |diff|={d:.3e} > {tol} actual={actual} expected={expected}")

def cmp_num(actual, expected, tol, label, errors):
    if actual is None:
        errors.append(f"{label}: missing actual")
        return
    d = abs(float(actual) - float(expected))
    if d > tol:
        errors.append(f"{label}: |diff|={d:.3e} > {tol} actual={actual} expected={expected}")

def build_input_comparison(actual):
    errors = []
    t = actual["traces"]

    # Camera background drag: (40,20)->(40,200)->(40,380): two 180px vertical deltas.
    q = (1.0, 0.0, 0.0, 0.0)
    exp = {"initial": camera_state(q)}
    q = apply_move(q, (0, 180)); exp["after_move_1"] = camera_state(q)
    q = apply_move(q, (0, 180)); exp["after_move_2"] = camera_state(q)
    exp["after_press"] = exp["initial"]
    exp["after_release"] = exp["after_move_2"]
    trace = t["camera_background_drag"]
    for key in ("initial", "after_press", "after_move_1", "after_move_2", "after_release"):
        for field in ("origin_view", "eye", "axis_x", "axis_y", "axis_z"):
            cmp_vec(trace[key].get(field), exp[key][field], 1e-5, f"camera_background_drag.{key}.{field}", errors)
        cmp_num(trace[key].get("simulation_frame"), 0, 0, f"camera_background_drag.{key}.simulation_frame", errors)
        if trace[key].get("phase") != "Stopped":
            errors.append(f"camera_background_drag.{key}.phase changed")
        if trace[key].get("source_popup", {}).get("visible"):
            errors.append(f"camera_background_drag.{key}: source popup unexpectedly opened")

    # Diagonal single vs split should match independent quaternion.
    q = (1.0, 0.0, 0.0, 0.0)
    q_single = apply_move(q, (360, 360))
    q_split = apply_move(apply_move(q, (180, 180)), (180, 180))
    exp_single = camera_state(q_single)
    exp_split = camera_state(q_split)
    trace = t["camera_diagonal_split"]
    for side, exp_state in (("single", exp_single), ("split", exp_split)):
        for field in ("eye", "axis_x", "axis_y", "axis_z"):
            cmp_vec(trace[side].get(field), exp_state[field], 1e-5, f"camera_diagonal_split.{side}.{field}", errors)
    for field in ("eye", "axis_x", "axis_y", "axis_z"):
        cmp_vec(trace["single"].get(field), trace["split"].get(field), 1e-5, f"camera_diagonal_split.single_vs_split.{field}", errors)

    # Vertical crossing and reversal restore initial orientation.
    q = (1.0, 0.0, 0.0, 0.0)
    exp = {"initial": camera_state(q)}
    q = apply_move(q, (0, 180)); exp["vertical_move"] = camera_state(q)
    q = apply_move(q, (0, 180)); exp["crossing_move"] = camera_state(q)
    q = apply_move(q, (0, -360)); exp["reversal_move"] = camera_state(q)
    exp["restored"] = camera_state(q)
    trace = t["camera_vertical_reversal"]
    for key in ("initial", "vertical_move", "crossing_move", "reversal_move", "restored"):
        for field in ("eye", "axis_x", "axis_y", "axis_z"):
            cmp_vec(trace[key].get(field), exp[key][field], 1e-5, f"camera_vertical_reversal.{key}.{field}", errors)

    # Wheel zoom: 960 delta units per power of two, ignored zero/horizontal, clamp [-12, 12].
    def scale(z):
        return 60.0 * (2.0 ** z)
    z = 0.0
    wheel_exp = {"initial": 0.0}
    z = z + 120/960.0; wheel_exp["angle_plus_120"] = z
    z = z - 120/960.0; wheel_exp["angle_minus_120"] = z
    wheel_exp["horizontal_angle_120"] = z
    wheel_exp["zero_delta"] = z
    z = z - 10/960.0; wheel_exp["pixel_minus_10"] = z
    z = max(-12.0, min(12.0, z + 1000000/960.0)); wheel_exp["max_zoom"] = z
    z = max(-12.0, min(12.0, z - 120/960.0)); wheel_exp["after_max_back_120"] = z
    z = max(-12.0, min(12.0, z - 1000000/960.0)); wheel_exp["min_zoom"] = z
    z = max(-12.0, min(12.0, z + 120/960.0)); wheel_exp["after_min_forward_120"] = z
    trace = t["wheel_zoom"]
    for key, expected_z in wheel_exp.items():
        expected_scale = scale(expected_z)
        cmp_num(trace[key].get("horizontal_scale"), expected_scale, max(1e-3, abs(expected_scale) * 1e-5),
                f"wheel_zoom.{key}.horizontal_scale", errors)
        cmp_vec(trace[key].get("axis_x"), [1.0, 0.0, 0.0], 1e-6, f"wheel_zoom.{key}.axis_x", errors)

    # Zero-size resize and preserved scale at z=240/960=0.25.
    trace = t["resize_zero"]
    z0 = 240/960.0
    cmp_num(trace["zoomed"].get("horizontal_scale"), scale(z0), max(1e-3, abs(scale(z0)) * 1e-5), "resize_zero.zoomed.horizontal_scale", errors)
    if trace["zero_width"].get("frame_available") is not False:
        errors.append("resize_zero.zero_width frame_available should be false")
    if trace["zero_height"].get("frame_available") is not False:
        errors.append("resize_zero.zero_height frame_available should be false")
    cmp_num(trace["restored"].get("horizontal_scale"), scale(z0), max(1e-3, abs(scale(z0)) * 1e-5), "resize_zero.restored.horizontal_scale", errors)
    cmp_vec(trace["restored"].get("axis_x"), [1.0, 0.0, 0.0], 1e-6, "resize_zero.restored.axis_x", errors)

    # Source click hit target: 24x24 logical pixels around projected source.
    trace = t["source_click_and_bounds"]
    center = trace.get("source_center")
    if center != [480, 320]:
        errors.append(f"source_click_and_bounds.source_center expected [480,320], actual {center}")
    def popup_visible(key):
        return trace[key].get("source_popup", {}).get("visible")
    # Qt QRectF::contains includes the edge points at exactly +/-12 logical px.
    for key, expect_visible in (("click_center", True), ("click_plus_11", True), ("click_plus_12", True),
                                ("click_minus_12", True), ("click_plus_13", False), ("click_minus_13", False)):
        got = popup_visible(key)
        if expect_visible is not None and got != expect_visible:
            errors.append(f"source_click_and_bounds.{key}: expected source_popup.visible={expect_visible}, got {got}")
    for key in ("click_center", "click_plus_11"):
        geom = trace[key].get("source_popup", {}).get("geometry")
        if geom and geom[2:] != [244, 184]:
            errors.append(f"source_click_and_bounds.{key}: popup size {geom[2:]} != [244,184]")
        if geom and geom[:2] != [358, 112]:
            errors.append(f"source_click_and_bounds.{key}: popup pos {geom[:2]} != [358,112]")
        for field in ("axis_x", "axis_y", "axis_z"):
            cmp_vec(trace[key].get(field), [1.0 if f == field[-1] else 0.0 for f in ("x", "y", "z")], 1e-6,
                    f"source_click_and_bounds.{key}.{field}", errors)
        cmp_num(trace[key].get("simulation_frame"), 0, 0, f"source_click_and_bounds.{key}.simulation_frame", errors)

    # Source drag threshold: below threshold is click (no orbit); at/above orbits and suppresses popup.
    trace = t["source_drag_threshold"]
    threshold = trace.get("start_drag_distance")
    if threshold is None:
        errors.append("source_drag_threshold.start_drag_distance missing")
        threshold = 10
    if trace["below_threshold"].get("after_below_threshold_move", {}).get("axis_y") != [0, 1, 0]:
        errors.append("source_drag_threshold below threshold should not orbit")
    if not trace["below_threshold"].get("after_release", {}).get("source_popup", {}).get("visible"):
        errors.append("source_drag_threshold below threshold release should open source popup")
    for label, delta in (("at_threshold", (threshold, 0)), ("beyond_threshold", (threshold + 20, 0))):
        q = apply_move((1.0, 0.0, 0.0, 0.0), delta)
        exp_state = camera_state(q)
        key = "after_threshold_move" if label == "at_threshold" else "after_beyond_move"
        for field in ("eye", "axis_x", "axis_y", "axis_z"):
            cmp_vec(trace[label][key].get(field), exp_state[field], 1e-5, f"source_drag_threshold.{label}.{field}", errors)
        if trace[label].get("after_release", {}).get("source_popup", {}).get("visible"):
            errors.append(f"source_drag_threshold.{label}: source popup must stay hidden")

    # Right click: resolution popup opens, scene/source unchanged, control bar ignores.
    trace = t["right_click"]
    for key, expected_visible, expected_pos in (("scene_right_click", True, [8, 112]),
                                                 ("source_right_click", True, [358, 172]),
                                                 ("control_bar_right_click", False, None)):
        popup = trace[key].get("resolution_popup", {})
        if popup.get("visible") != expected_visible:
            errors.append(f"right_click.{key}: resolution_popup.visible {popup.get('visible')} != {expected_visible}")
        if expected_pos is not None and popup.get("geometry") and popup["geometry"][:2] != expected_pos:
            errors.append(f"right_click.{key}: geometry {popup['geometry']} expected pos {expected_pos}")
        if popup.get("geometry") and popup["geometry"][2:] != [244, 136]:
            errors.append(f"right_click.{key}: popup size {popup['geometry'][2:]} != [244,136]")
        if trace[key].get("source_popup", {}).get("visible"):
            errors.append(f"right_click.{key}: source popup unexpectedly opened")
        for field in ("axis_x", "axis_y", "axis_z"):
            cmp_vec(trace[key].get(field), trace["initial"].get(field), 1e-6, f"right_click.{key}.{field}", errors)
        cmp_num(trace[key].get("simulation_frame"), 0, 0, f"right_click.{key}.simulation_frame", errors)

    # AV commit: valid decimal accepted, invalid/negative/NaN revert.
    trace = t["av_commit"]
    for key, exp_av in (("popup_opened", 0.0), ("after_valid_commit", 7.25),
                        ("after_negative_commit", 7.25), ("after_nan_commit", 7.25),
                        ("after_decimal_commit", 0.53)):
        cmp_num(trace[key].get("av"), exp_av, 1e-9, f"av_commit.{key}.av", errors)
    if not trace["popup_opened"].get("source_popup", {}).get("visible"):
        errors.append("av_commit source popup did not open")
    for key in ("after_valid_commit", "after_negative_commit", "after_nan_commit", "after_decimal_commit"):
        if not trace[key].get("source_popup", {}).get("visible"):
            errors.append(f"av_commit.{key}: source popup closed unexpectedly")

    # Resolution right-click selection: click resolution-5 applies N=5 and retains popup until Escape.
    trace = t["resolution_select"]
    if not trace["opened"].get("resolution_popup", {}).get("visible"):
        errors.append("resolution_select: popup did not open")
    if trace["opened"].get("resolution_popup", {}).get("geometry") != [178, 52, 244, 136]:
        errors.append(f"resolution_select: opened geometry {trace['opened'].get('resolution_popup', {}).get('geometry')} != [178,52,244,136]")
    cmp_num(trace["after_click_5"].get("resolution"), 5, 0, "resolution_select.after_click_5.resolution", errors)
    if trace.get("current_text") != "5":
        errors.append(f"resolution_select.current_text expected '5', got {trace.get('current_text')!r}")
    if not trace["after_click_5"].get("resolution_popup", {}).get("visible"):
        errors.append("resolution_select: popup closed on selection")
    if trace["after_escape"].get("resolution_popup", {}).get("visible") is not False:
        errors.append("resolution_select: Escape did not close popup")
    cmp_num(trace["after_escape"].get("resolution"), 5, 0, "resolution_select.after_escape.resolution", errors)

    # Run control buttons: Play -> Running, Pause -> Paused, Resume -> Running, Stop -> Stopped/0.
    trace = t["run_control_transitions"]
    exp_phases = {"initial": "Stopped", "after_play": "Running", "after_pause": "Paused",
                  "after_resume": "Running", "after_stop": "Stopped"}
    for key, phase in exp_phases.items():
        if trace[key].get("phase") != phase or trace[key].get("clock_phase") != phase:
            errors.append(f"run_control_transitions.{key}: phase/clock_phase {trace[key].get('phase')}/{trace[key].get('clock_phase')} != {phase}")
    for key in ("initial", "after_stop"):
        cmp_num(trace[key].get("simulation_frame"), 0, 0, f"run_control_transitions.{key}.simulation_frame", errors)

    return errors

def build_input_expectations():
    """Machine-readable independent input expectations for downstream consumers."""
    def cam(deltas):
        q = (1.0, 0.0, 0.0, 0.0)
        for d in deltas:
            q = apply_move(q, d)
        return camera_state(q)

    def state(exp_cam):
        out = dict(exp_cam)
        out["simulation_frame"] = 0
        out["phase"] = "Stopped"
        out["source_popup_visible"] = False
        return out

    def scale(z):
        return r15(60.0 * (2.0 ** z))

    bg_initial = state(cam([]))
    bg_move1 = state(cam([(0, 180)]))
    bg_move2 = state(cam([(0, 180), (0, 180)]))
    diag_single = cam([(360, 360)])
    diag_split = cam([(180, 180), (180, 180)])
    vert_initial = cam([])
    vert_move = cam([(0, 180)])
    vert_cross = cam([(0, 180), (0, 180)])
    vert_restore = cam([(0, 180), (0, 180), (0, -360)])

    wheel_steps = [
        ("initial", 0.0),
        ("angle_plus_120", 120 / 960.0),
        ("angle_minus_120", 0.0),
        ("horizontal_angle_120", 0.0),
        ("zero_delta", 0.0),
        ("pixel_minus_10", -10 / 960.0),
        ("max_zoom", 12.0),
        ("after_max_back_120", 12.0 - 120 / 960.0),
        ("min_zoom", -12.0),
        ("after_min_forward_120", -12.0 + 120 / 960.0),
    ]
    wheel_exp = {k: {"log2_zoom": r15(z), "horizontal_scale": scale(z)} for k, z in wheel_steps}

    threshold = 10
    at_threshold = cam([(threshold, 0)])
    beyond_threshold = cam([(threshold + 20, 0)])

    return {
        "camera": {
            "delta_rule": "For move delta (dx,dy): axis=(dy,dx,0), angle_deg=0.5*|(dx,dy)|, rotation=fromAxisAndAngle(axis,angle_deg), orientation=normalize(rotation*orientation). worldToView=translate(0,0,-10)*rotate(orientation).",
            "tol": 1e-5,
            "camera_background_drag": {
                "initial": bg_initial,
                "after_press": bg_initial,
                "after_move_1": bg_move1,
                "after_move_2": bg_move2,
                "after_release": bg_move2,
            },
            "camera_diagonal_split": {
                "single": diag_single,
                "split": diag_split,
                "single_vs_split_tol": 1e-5,
            },
            "camera_vertical_reversal": {
                "initial": vert_initial,
                "vertical_move": vert_move,
                "crossing_move": vert_cross,
                "reversal_move": vert_restore,
                "restored": vert_restore,
            },
        },
        "wheel_zoom": {
            "rule": "delta = angleDelta().y() if nonzero else pixelDelta().y(); zero ignored; log2Zoom += delta/960 clamped [-12,12]; horizontal angle ignored; horizontal_scale = 60*2^log2Zoom / DPR.",
            "tol_relative": 1e-5,
            "steps": wheel_exp,
        },
        "resize_zero": {
            "rule": "zoom at delta 240 => log2Zoom=0.25; zero width/height returns no frame; restoring size keeps same zoom scale.",
            "zoomed_horizontal_scale": scale(0.25),
            "zero_width_frame_available": False,
            "zero_height_frame_available": False,
            "restored_horizontal_scale": scale(0.25),
        },
        "source_click_and_bounds": {
            "view_size": [960, 640],
            "source_center": [480, 320],
            "box_rule": "24x24 logical px around projected source; QRectF::contains includes edge points at exactly +/-12.",
            "offsets": {"click_center": [0, 0], "click_plus_11": [11, 0], "click_plus_12": [12, 0],
                        "click_minus_12": [-12, 0], "click_plus_13": [13, 0], "click_minus_13": [-13, 0]},
            "popup_visible": {"click_center": True, "click_plus_11": True, "click_plus_12": True,
                              "click_minus_12": True, "click_plus_13": False, "click_minus_13": False},
            "source_popup_geometry": [358, 112, 244, 184],
        },
        "source_drag_threshold": {
            "rule": "Manhattan distance < Qt startDragDistance keeps click intent; >= threshold orbits and suppresses popup. Below-threshold move keeps orientation.",
            "qt_threshold_default": threshold,
            "below_threshold": {"no_orbit": True, "orientation": bg_initial, "source_popup_visible_on_release": True},
            "at_threshold": {"camera": at_threshold, "source_popup_visible_on_release": False},
            "beyond_threshold": {"camera": beyond_threshold, "source_popup_visible_on_release": False},
        },
        "right_click": {
            "rule": "Right press opens 244x136 resolution popup anchored above/below and 8 px clamped unless on a popup/control bar; source popup stays hidden; simulation/camera unchanged.",
            "scene": {"resolution_popup_geometry": [8, 112, 244, 136], "source_popup_visible": False},
            "source": {"resolution_popup_geometry": [358, 172, 244, 136], "source_popup_visible": False},
            "control_bar": {"resolution_popup_visible": False, "source_popup_visible": False},
        },
        "av_commit": {
            "rule": "Accepted decimal commits av; negative/NaN rejected and av retained; source popup stays open.",
            "expected_av": {"popup_opened": 0.0, "after_valid_commit": 7.25, "after_negative_commit": 7.25,
                            "after_nan_commit": 7.25, "after_decimal_commit": 0.53},
        },
        "resolution_select": {
            "rule": "Right click at (300,200) opens 244x136 popup at [178,52]; clicking 5 sets resolution 5; Escape closes popup and keeps resolution.",
            "opened_geometry": [178, 52, 244, 136],
            "after_click_5_resolution": 5,
            "current_text": "5",
            "after_escape_popup_visible": False,
            "after_escape_resolution": 5,
        },
        "run_control_transitions": {
            "rule": "Play/Pause/Resume/Stop transitions on view and clock; Stopped frame 0.",
            "phases": {"initial": "Stopped", "after_play": "Running", "after_pause": "Paused",
                       "after_resume": "Running", "after_stop": "Stopped"},
            "stopped_frames": {"initial": 0, "after_stop": 0},
        },
    }


def main():
    actual_path = pathlib.Path(sys.argv[1])
    out_path = pathlib.Path(sys.argv[2])
    actual = json.loads(actual_path.read_text())

    frames = [frame_row(f, av, n) for f in FRAMES for av in AVS for n in LEVELS]
    roles = [classify(f, n, a, c) for f in FRAMES for n in LEVELS for a, c in FLAGS]
    errors = build_input_comparison(actual)

    artifact = {
        "schema": "chaos-s0-fixtures-v1",
        "model": "DeepSeek V4.1 Flash 1214 (opencode-go/deepseek-v4.1-flash)",
        "baseline_revision": "f5a920b8a6fffa6357aa8e6876c4c6977bf5eeb6",
        "derivation": {
            "frames": "t = frame/60; sourceX = AV*t; emit k >= 0 exactly when 60k < N*frame; emissionTime = k/N; centerX = AV*emissionTime; radius = t - emissionTime; positive-radius waves only (k=0..ceil(N*frame/60)-1).",
            "roles": "Alternating off: source Chosen, all shells Chosen. Alternating on: source Chosen when floor(frame/60) even else Paired. Complementary display on: Chosen for even floor(k/N), Paired for odd. Complementary display off: Hidden for odd floor(k/N) except shared boundaries k % N == 0, which are Chosen.",
            "camera": "Background/source drag delta (dx,dy): axis=(dy,dx,0), angle=0.5*|axis| degrees, quaternion premultiplied and normalized. worldToView = translate(0,0,-10) * rotate(q). Wheel: y angleDelta else y pixelDelta; zero ignored; log2Zoom += delta/960 clamped to [-12,12]; only y axis used.",
            "popup": "Source hit box is 24x24 logical px centered at the projected source; QRectF::contains includes edge points at exactly +/-12 logical px. Source popup 244x184; resolution popup 244x136; clamp/inset 8 px. Drag threshold is Qt startDragDistance(); below it a source press/release requests the source popup, at/above it orbits.",
            "independent": "All expectations in this file are computed by Python from the architecture equations above, not from production helpers or captured output."
        },
        "critical_frames": FRAMES,
        "av_values": AVS,
        "resolution_levels": LEVELS,
        "frame_expectations": frames,
        "role_expectations": roles,
        "input_expectations": build_input_expectations(),
        "input_actual_traces": actual,
        "input_comparison": {
            "passed": len(errors) == 0,
            "error_count": len(errors),
            "errors": errors,
        },
    }
    out_path.write_text(json.dumps(artifact, indent=2) + "\n")
    print(f"frames={len(frames)} roles={len(roles)} input_errors={len(errors)}")
    for e in errors[:30]:
        print("  " + e)
    return 0 if not errors else 1

if __name__ == "__main__":
    sys.exit(main())
