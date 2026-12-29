#!/usr/bin/env python3
"""Generate the telemetry payload-to-screen dataflow diagram."""

from pathlib import Path

from graphviz import Digraph


ROOT = Path(__file__).resolve().parents[1]
DOCS_DIR = ROOT / "docs"

PAYLOADS = (
    ("motion", "motion\nKinematics"),
    ("attitude", "attitude\nAttitude"),
    ("gnss", "gnss\nGnssFix"),
    ("imu", "imu\nImuSample"),
    ("trip", "trip\nTripStats"),
    ("bike", "bike\nBikeSensors"),
    ("navigation", "navigation\nNavigationPlan"),
)

SOURCE_COLORS = {
    "motion": "#2563eb",
    "attitude": "#7c3aed",
    "gnss": "#059669",
    "imu": "#d97706",
    "trip": "#db2777",
    "bike": "#0891b2",
    "navigation": "#ea580c",
}

SCREENS = (
    ("dashboard", "DashboardScreen"),
    ("trip_stats", "TripStatsScreen"),
    ("clock", "ClockScreen"),
    ("timer", "TimerScreen"),
    ("attitude_indicator", "AttitudeIndicatorScreen"),
    ("gnss_status", "GnssStatusScreen"),
)

# Labels identify the VehicleMetrics values populated from the payload and read
# by the destination screen. Only paths present in main.cpp and screen code
# belong here.
FLOWS = (
    ("motion", "dashboard", "speed_kph"),
    ("motion", "trip_stats", "max_speed_kph"),
    ("motion", "attitude_indicator", "speed_mps, altitude_m"),
    ("motion", "gnss_status", "speed_kph"),
    ("attitude", "attitude_indicator", "roll_deg, pitch_deg, heading_deg"),
    ("attitude", "gnss_status", "heading_deg"),
    ("gnss", "dashboard", "speed_kph (fallback)"),
    ("gnss", "trip_stats", "max_speed_kph (speed fallback)"),
    ("gnss", "attitude_indicator", "heading_deg (optional override)"),
    ("gnss", "gnss_status", "GNSS fields, speed_kph (fallback)"),
    ("trip", "dashboard", "avg_speed_kph, moving_time_sec"),
    ("trip", "trip_stats", "avg_speed_kph, trip_distance_km, moving_time_sec"),
    ("bike", "trip_stats", "cadence_rpm"),
    ("navigation", "dashboard", "distance_to_target_m, remaining_waypoints"),
)


def build_diagram() -> Digraph:
    graph = Digraph(
        name="telemetry_flow",
        graph_attr={
            "rankdir": "LR",
            "bgcolor": "white",
            "pad": "0.25",
            "nodesep": "0.45",
            "ranksep": "0.9",
            "fontname": "Helvetica",
        },
        edge_attr={"fontname": "Helvetica", "fontsize": "9", "color": "#536273"},
    )

    with graph.subgraph(name="cluster_sources") as sources:
        sources.attr(
            label="TelemetryState payloads",
            color="#8091a5",
            style="rounded,filled",
            fillcolor="#f2f5f9",
            fontname="Helvetica",
        )
        sources.attr(
            "node",
            shape="box",
            style="rounded,filled",
            fillcolor="white",
            fontname="Helvetica",
        )
        for node_id, label in PAYLOADS:
            sources.node(
                node_id,
                label,
                color=SOURCE_COLORS[node_id],
                fontcolor=SOURCE_COLORS[node_id],
            )

    with graph.subgraph(name="cluster_screens") as screens:
        screens.attr(
            label="UI Screens / Pages",
            color="#8091a5",
            style="rounded,filled",
            fillcolor="#f7f4ed",
            fontname="Helvetica",
        )
        screens.attr(
            "node",
            shape="component",
            style="filled",
            color="#9a7b45",
            fillcolor="white",
            fontname="Helvetica",
        )
        for node_id, label in SCREENS:
            screens.node(node_id, label)

    for source, destination, label in FLOWS:
        graph.edge(
            source,
            destination,
            label=label,
            color=SOURCE_COLORS[source],
            fontcolor=SOURCE_COLORS[source],
        )

    return graph


def main() -> None:
    DOCS_DIR.mkdir(parents=True, exist_ok=True)
    graph = build_diagram()
    (DOCS_DIR / "telemetry_flow.dot").write_text(graph.source, encoding="utf-8")
    (DOCS_DIR / "telemetry_flow.svg").write_bytes(graph.pipe(format="svg"))
    (DOCS_DIR / "telemetry_flow.png").write_bytes(graph.pipe(format="png"))


if __name__ == "__main__":
    main()
