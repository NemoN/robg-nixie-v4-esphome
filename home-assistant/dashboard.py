"""Generate the clock's storage-mode Home Assistant dashboard as JSON."""
import json
from pathlib import Path

import yaml


TRANSLATIONS = Path(__file__).resolve().parents[1] / "esphome" / "components" / "robg_nixie" / "translations"
ENTITIES = {
    "language": "select.nixie_uhr_language",
    "display": "switch.nixie_uhr_anzeige",
    "hour_24": "switch.nixie_uhr_24_stunden_anzeige",
    "brightness": "number.nixie_uhr_hintergrund_leds",
    "effect": "select.nixie_uhr_kathodenschutz",
    "separator": "select.nixie_uhr_trenner",
    "time_valid": "binary_sensor.nixie_uhr_uhrzeit_gultig",
    "reset_reason": "sensor.nixie_uhr_letzter_neustartgrund",
}


def selection_cards(key, labels, registry):
    options = dict(zip(registry[f"{key}_options"], labels[f"{key}_options"], strict=True))
    entity = ENTITIES[key]
    current = f"{{{{ {options!r}.get(states('{entity}'), {labels['unavailable']!r}) }}}}"
    buttons = [
        {
            "type": "button", "name": label, "show_icon": False,
            "tap_action": {
                "action": "perform-action", "perform_action": "select.select_option",
                "target": {"entity_id": entity}, "data": {"option": value},
            },
        }
        for value, label in options.items()
    ]
    return [
        {"type": "markdown", "text_only": True, "content": f"**{labels[key]}** · {current}"},
        {"type": "grid", "square": False, "columns": 2 if key == "separator" else 3, "cards": buttons},
    ]


def diagnostics(labels):
    reason = ENTITIES["reset_reason"]
    sync = ENTITIES["time_valid"]
    states = {"on": labels["synchronized"], "off": labels["waiting"]}
    reasons = {**labels["reset_reasons"], "unknown": labels["unavailable"], "unavailable": labels["unavailable"]}
    content = (
        f"{{% set reason = states('{reason}') %}}"
        f"**{labels['time_valid']}** · {{{{ {states!r}.get(states('{sync}'), {labels['unavailable']!r}) }}}}\n\n"
        f"**{labels['reset_reason']}** · "
        f"{{{{ reason | replace('Reboot request from ', {labels['reboot_prefix']!r}, 1) "
        f"if reason.startswith('Reboot request from ') else {reasons!r}.get(reason, reason) }}}}"
    )
    return {"type": "markdown", "text_only": True, "content": content}


def clock_panel(code, labels, registry):
    rows = [{"entity": ENTITIES[key], "name": labels[key]} for key in ("display", "hour_24")]
    return {
        "type": "conditional",
        "conditions": [{"condition": "state", "entity": ENTITIES["language"], "state": code}],
        "card": {"type": "vertical-stack", "cards": [
            {"type": "entities", "title": labels["device_name"], "show_header_toggle": False, "entities": rows},
            {"type": "tile", "entity": ENTITIES["brightness"], "name": labels["brightness"],
             "features": [{"type": "numeric-input", "style": "slider"}]},
            *selection_cards("effect", labels, registry),
            {
                "type": "conditional",
                "conditions": [{"condition": "state", "entity": ENTITIES["separator"],
                                "state": registry["separator_options"]}],
                "card": {"type": "vertical-stack", "cards": selection_cards("separator", labels, registry)},
            },
            diagnostics(labels),
        ]},
    }


def dashboard():
    languages = {code: yaml.safe_load((TRANSLATIONS / f"{code.lower()}.yaml").read_text()) for code in ("DE", "EN")}
    registry = languages["DE"]
    cards = [{"type": "entities", "entities": [
        {"entity": ENTITIES["language"], "name": registry["language_label"]},
    ]}]
    cards.extend(clock_panel(code, labels, registry) for code, labels in languages.items())
    # A single column keeps the active panel immediately below the language selector.
    return {"views": [{"title": "Nixie", "path": "clock", "type": "masonry",
                       "cards": [{"type": "vertical-stack", "cards": cards}]}]}


if __name__ == "__main__":
    print(json.dumps(dashboard(), ensure_ascii=False, indent=2))
