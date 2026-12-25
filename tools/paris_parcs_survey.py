"""BD TOPO ids and LiDAR sections in the local frames. Lengths in metres."""

TILES = {
    "0649_6865": "e22d02b93d7f335ef83d8c0ef4a92b118ddb62756e4f9cdb7e47278a7f8c1373",
    "0649_6866": "3dcc0aca0f223f710e10ebfcee5041e19f4b5f86abb9454fee771a57d2dc738d",
    "0649_6867": "9b1cd46ae3fe7944bb80def2692b2688ab496f73212cf0b919fc528f5566c065",
    "0648_6862": "e47eea9a2bd75e911ca1b5c1de86d34dee80181d34ffb7dc60c3a75888af4757",
    "0653_6863": "2bc06b1c134de300747cfc6eeeefe33bf5ea8ea3de63ffed6608f82061e0004a",
}

STUDIES = {
    "monceau": (
        ("0649_6865",),
        (1539, -2568, 0.0),
        (),
        {
            "street": (32, -13, 2.1),
            "water_naumachie": (16, -17, 4.4),
            "court_north": (17, -27, 2.3),
            "court_south": (-28, 32, 1.97),
            "court_west": (-23, 3, 1.79),
            "bank": (29, -13, 1.09),
            "court_bridge": (-38.55, 35.9, 0.87),
            "court_slope": (-40.26, 29.11, 1.18),
        },
    ),
    "batignolles": (
        ("0649_6866", "0649_6867"),
        (1709, -3843, -0.421),
        (),
        {
            "street": (3, -72, 2.6),
            "water_main": (17, -45, 15.0),
            "water_upper": (32, 7, 9),
            "water_lower": (65, 22, 10.0),
            "deck_high": (58, -10, 2.67),
            "court_side": (40, -49, 1.5),
            "court_left": (-36, -70, 2.3),
            "court_lower": (48, 41, 1.81),
            "court_path": (41, 11, 1.62),
        },
    ),
    "champ": (
        ("0648_6862", "0648_6863"),
        (334.31, -166.92, 0.7676),
        (),
        {
            "street": (69, 8, 2.53),
            "court_south": (-8, 120, 1.91),
            "court_north": (6, -103, 2.36),
            "court_ne": (34, -70, 1.81),
            "court_sw": (17, 91, 3.46),
            "court_a": (107, 8, 3),
            "court_b": (183, 9, 3),
            "court_c": (237, 8, 3),
            "court_d": (313, 10, 3),
            "court_e": (434, 11, 3.8),
            "court_f": (570, 13, 3.9),
            "court_g": (627, 13, 3.9),
            "court_h": (728, 13, 3.72),
        },
    ),
    "temple": (
        ("0653_6863",),
        (5234, -784, 0.58),
        ("0000160451",),
        {
            "street": (-20, 5, 2.11),
            "court_lake": (11, 10, 1.83),
            "roof_music": (-33.52, 8.63, 1.23),
            "court_music": (-27.3, 9.43, 1.21),
            "court_island": (-6, -10, 1.74),
            "court_bank": (-11, 7, 1.63),
            "court_edge": (14.27, 5, 1.63),
            "court_path": (-15, -6, 1.6),
        },
    ),
}
