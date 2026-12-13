"""Building generator: interface (PARMS) and facade module registry (MODULES) - BOOTSTRAP ONLY.

Used once by build.py to create the HDA, and afterwards only to validate presets. When the interface of
the HDA differs from PARMS, the HDA is right: hb.py reads the parms from the HDA and reports the drift.
To add a module or a parm later, edit the HDA in place (hb.py edit, references/module_library.md),
not this file.
"""
from ...parms import ParmSpec as P

TYPE_NAME = "bldg::building_generator::1.0"
LABEL = "Building Generator"

MATS = ("wall", "trim", "frame", "glass", "door", "roof")


class ModuleDef:
    def __init__(self, token, label, vex, nominal, note):
        self.token, self.label, self.vex, self.nominal, self.note = token, label, vex, nominal, note


MODULES = [
    ModuleDef("W0", "Plain wall bay", "mod_w0.vfl", "floor_h", "solid wall, used to fill and on blind facades"),
    ModuleDef("W", "Window bay", "mod_w.vfl", "floor_h", "rect opening, frame, mullion, glass, sill, optional header"),
    ModuleDef("D", "Door bay", "mod_d.vfl", "ground_h", "door opening to the ground, frame, door slab"),
    ModuleDef("S", "Shopfront bay", "mod_s.vfl", "ground_h", "piers, bulkhead, large glazing, sign band"),
]

ROOF_TYPES = ("Flat + parapet", "Gable", "Hip")

PARMS = [
    # ---------------- Presets
    P("Presets", "preset", "Preset", "string", "", menu_script="hou.phm().preset_menu(kwargs['node'])",
      help="Presets embedded in the HDA (section presets.json)"),
    P("Presets", "apply_preset", "Apply Preset", "button", None,
      callback="hou.phm().apply_preset(kwargs['node'])"),
    # ---------------- Footprint
    P("Footprint", "footprint_mode", "Footprint", "menu", 0, menu=("Rectangle", "Input curve"),
      help="Input curve: closed/open polyline on input 1 (e.g. a spline from Unreal)"),
    P("Footprint", "width", "Width (X)", "float", 10.0, 2.0, 60.0, help="rectangle width, metres"),
    P("Footprint", "depth", "Depth (Z)", "float", 8.0, 2.0, 60.0, help="rectangle depth, metres"),
    # ---------------- Floors
    P("Floors", "ground_h", "Ground Floor Height", "float", 3.6, 2.4, 8.0),
    P("Floors", "floor_n", "Upper Floors", "int", 2, 0, 12),
    P("Floors", "floor_h", "Upper Floor Height", "float", 3.0, 2.4, 6.0),
    P("Floors", "wall_t", "Wall Thickness", "float", 0.3, 0.1, 1.0, help="core is inset by this"),
    # ---------------- Facade
    P("Facade", "bay_w", "Bay Width", "float", 2.2, 0.8, 6.0, help="target width; bays are fitted per facade"),
    P("Facade", "front_edge", "Front Facade Edge", "int", 0, 0, 16, help="footprint edge index of the front"),
    P("Facade", "ground_front", "Ground Front Pattern", "string", "S D S",
      help="tokens per bay: W0 W D S; repeated to fill; exact if count matches"),
    P("Facade", "ground_side", "Ground Side Pattern", "string", "W0"),
    P("Facade", "upper_front", "Upper Front Pattern", "string", "W"),
    P("Facade", "upper_side", "Upper Side Pattern", "string", "W W0"),
    P("Facade", "center_door", "Door On Centre Bay", "toggle", 1,
      help="if the ground pattern has one D and fewer tokens than bays, put D on the centre bay"),
    # ---------------- Modules
    P("Modules", "win_w", "Window Width (of bay)", "float", 0.55, 0.1, 0.95),
    P("Modules", "win_h", "Window Height (of floor)", "float", 0.55, 0.1, 0.9),
    P("Modules", "sill_h", "Sill Height", "float", 0.9, 0.0, 2.0),
    P("Modules", "frame_w", "Frame Width", "float", 0.08, 0.02, 0.3),
    P("Modules", "frame_d", "Frame Depth (out)", "float", 0.06, 0.0, 0.3),
    P("Modules", "sill_out", "Sill Overhang", "float", 0.1, 0.0, 0.4),
    P("Modules", "win_header", "Window/Door Header", "toggle", 1),
    P("Modules", "door_w", "Door Width", "float", 1.2, 0.6, 4.0),
    P("Modules", "door_h", "Door Height", "float", 2.4, 1.8, 5.0),
    P("Modules", "shop_pier", "Shop Pier Width", "float", 0.2, 0.05, 1.0),
    P("Modules", "shop_bulkhead", "Shop Bulkhead Height", "float", 0.6, 0.0, 1.5),
    P("Modules", "shop_sign_h", "Shop Sign Band", "float", 0.7, 0.0, 2.0),
    # ---------------- Trims
    P("Trims", "plinth_h", "Plinth Height", "float", 0.5, 0.0, 2.0, help="0 disables"),
    P("Trims", "plinth_out", "Plinth Out", "float", 0.08, 0.0, 0.5),
    P("Trims", "band_h", "Floor Band Height", "float", 0.22, 0.0, 1.0),
    P("Trims", "band_out", "Floor Band Out", "float", 0.08, 0.0, 0.5),
    P("Trims", "cornice_h", "Cornice Height", "float", 0.45, 0.0, 2.0),
    P("Trims", "cornice_out", "Cornice Out", "float", 0.3, 0.0, 1.0),
    P("Trims", "pilaster_w", "Corner Pilaster Width", "float", 0.45, 0.0, 2.0, help="0 disables; bays start after it"),
    P("Trims", "pilaster_out", "Corner Pilaster Out", "float", 0.08, 0.0, 0.5),
    # ---------------- Roof
    P("Roof", "roof_type", "Roof Type", "menu", 1, menu=ROOF_TYPES,
      help="gable/hip use the oriented bounding rectangle of the footprint (edge 0)"),
    P("Roof", "roof_pitch", "Pitch (deg)", "float", 38.0, 5.0, 70.0),
    P("Roof", "roof_overhang", "Overhang", "float", 0.4, 0.0, 2.0),
    P("Roof", "parapet_h", "Parapet Height (flat)", "float", 0.8, 0.0, 3.0),
    P("Roof", "chimney", "Chimney", "toggle", 1),
    P("Roof", "chimney_size", "Chimney Size", "float", 0.8, 0.2, 3.0),
    P("Roof", "chimney_h", "Chimney Above Ridge", "float", 0.8, 0.0, 5.0),
    # ---------------- Look (viewport Cd per material id, used to compare against the concept)
] + [P("Look", "col_" + m, m.title() + " Colour", "color", c) for m, c in zip(MATS, (
    (0.78, 0.68, 0.55), (0.88, 0.85, 0.78), (0.30, 0.22, 0.16),
    (0.35, 0.50, 0.60), (0.45, 0.18, 0.12), (0.45, 0.20, 0.16)))] + [
    P("Look", "uv_tile", "UV Tile Size (m)", "float", 2.0, 0.1, 20.0, help="world-space box UVs: metres per 0-1 UV"),
    # ---------------- Unreal (Houdini Engine)
] + [P("Unreal", "ue_" + m, m.title() + " Material", "string", "/Game/Env/Materials/MI_%s.MI_%s" % (m.title(), m.title()),
       help="written to prim attribute unreal_material") for m in MATS]
