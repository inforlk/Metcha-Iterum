# Posiciones medidas en la imagen original (597x1518 px). Panel 10HP: 50.8 x 128.5 mm
SX, SY = 597 / 50.8, 1518 / 128.5
def mm(x, y): return (round(x / SX, 3), round(y / SY, 3))
PX = {
    "PITCH_PARAM": (105.5, 222.5), "ENV_PARAM": (494.7, 225.9), "LPF_PARAM": (297.9, 353.6),
    "BASH_PARAM": (104.9, 481.3), "SAWMOD_PARAM": (494.9, 480.7), "SMASH_PARAM": (298.1, 607.1),
    "DEEP_PARAM": (104.4, 749.3),
    "SLM_PARAM": (506.1, 691.0), "BAT_PARAM": (505.1, 796.0),
    "PITCH_INPUT": (63.0, 983.8), "ENV_INPUT": (215.4, 983.8), "SLM_INPUT": (373.1, 983.8), "BAT_INPUT": (535.6, 983.6),
    "BASH_INPUT": (63.0, 1157.2), "LPF_INPUT": (217.5, 1157.7), "SAWMOD_INPUT": (374.5, 1157.6), "ENV_OUTPUT": (536.5, 1157.6),
    "DEEP_INPUT": (63.0, 1330.7), "SMASH_INPUT": (217.0, 1330.1), "TRIG_INPUT": (373.5, 1330.1), "OUT_OUTPUT": (536.5, 1330.1),
    # luces
    "TRIG_LIGHT_L": (266.4, 234.0), "TRIG_LIGHT_R": (342.2, 233.9),
    "HIT_LIGHT_L": (250.0, 758.5), "HIT_LIGHT_R": (327.0, 758.5),
    "SLM_LIGHT": (407.2, 675.6), "BAT_LIGHT": (407.2, 780.6),
}
P = {k: mm(*v) for k, v in PX.items()}
KNOB_R_PX, JACK_R_PX, BTN_R_PX, LED_R_PX = 55.5, 54.5, 45.0, 20.6
SCREWS_PX = [(90, 33), (510, 33), (90, 1483), (510, 1483)]
