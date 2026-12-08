import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import binary_sensor, esp32, number, select, sensor, switch, time
from esphome.const import CONF_BRIGHTNESS, CONF_EFFECT, CONF_ID, CONF_OPTIONS, CONF_TIME_ID, DEVICE_CLASS_DURATION, UNIT_SECOND

DEPENDENCIES = ["esp32", "time"]
AUTO_LOAD = ["binary_sensor", "number", "select", "sensor", "switch"]
CONF_REVERSE_TUBES = "reverse_tubes"
CONF_USE_BUFFER = "use_buffer"
CONF_DISPLAY = "display"
CONF_SEPARATOR = "separator"
CONF_HOUR_24 = "hour_24"
CONF_TIME_VALID = "time_valid"
CONF_COUNTDOWN_REMAINING = "countdown_remaining"

# Keep the original option order because the indices are persisted in flash.
def labeled_select(defaults):
    count = len(defaults)
    return select.select_schema(select.ApplySelect).extend({
        cv.Optional(CONF_OPTIONS, default=defaults): cv.All(
            cv.ensure_list(cv.string_strict), cv.Length(min=count, max=count)
        )
    })


robg_ns = cg.esphome_ns.namespace("robg_nixie")
RobgNixie = robg_ns.class_("RobgNixie", cg.Component)

CONFIG_SCHEMA = cv.All(
    cv.Schema({
        cv.GenerateID(): cv.declare_id(RobgNixie),
        cv.Required(CONF_TIME_ID): cv.use_id(time.RealTimeClock),
        cv.Optional(CONF_REVERSE_TUBES, default=True): cv.boolean,
        cv.Optional(CONF_USE_BUFFER, default=True): cv.boolean,
        cv.Optional(CONF_DISPLAY): switch.switch_schema(
            switch.ApplySwitch, default_restore_mode="DISABLED", block_inverted=True
        ),
        cv.Optional(CONF_EFFECT): labeled_select(["Off", "Slot machine", "Interval"]),
        cv.Optional(CONF_SEPARATOR): labeled_select(["Off", "PM", "Blink every second", "Blink every second + PM"]),
        cv.Optional(CONF_HOUR_24): switch.switch_schema(
            switch.ApplySwitch, default_restore_mode="DISABLED", block_inverted=True
        ),
        cv.Optional(CONF_BRIGHTNESS): number.number_schema(number.ApplyNumber),
        cv.Optional(CONF_TIME_VALID): binary_sensor.binary_sensor_schema(),
        cv.Optional(CONF_COUNTDOWN_REMAINING): sensor.sensor_schema(
            unit_of_measurement=UNIT_SECOND, device_class=DEVICE_CLASS_DURATION, accuracy_decimals=0
        ),
    }).extend(cv.COMPONENT_SCHEMA),
    esp32.only_on_variant(supported=[esp32.VARIANT_ESP32]),
)


async def to_code(config):
    esp32.include_builtin_idf_component("esp_driver_gptimer")
    esp32.add_idf_sdkconfig_option("CONFIG_GPTIMER_ISR_CACHE_SAFE", True)
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_time(await cg.get_variable(config[CONF_TIME_ID])))
    cg.add(var.set_reverse_tubes(config[CONF_REVERSE_TUBES]))
    cg.add(var.set_use_buffer(config[CONF_USE_BUFFER]))

    selects = select.sub_selects(config, parent=var)
    await selects(CONF_EFFECT, var.set_effect_select, options=config.get(CONF_EFFECT, {}).get(CONF_OPTIONS, []),
                  apply="set_effect(index)")
    await selects(CONF_SEPARATOR, var.set_separator_select, options=config.get(CONF_SEPARATOR, {}).get(CONF_OPTIONS, []),
                  apply="set_separator(index)")
    switches = switch.sub_switches(config, parent=var)
    await switches(CONF_DISPLAY, var.set_display_switch, apply="set_display_enabled(state)")
    await switches(CONF_HOUR_24, var.set_hour_24_switch,
                   apply="set_24_hour(state)")
    numbers = number.sub_numbers(config, parent=var)
    await numbers(CONF_BRIGHTNESS, var.set_brightness_number, min_value=0, max_value=9,
                  step=1, apply="set_brightness(value)")
    sensors = binary_sensor.sub_binary_sensors(config)
    await sensors(CONF_TIME_VALID, var.set_time_valid_binary_sensor)
    await sensor.sub_sensors(config)(CONF_COUNTDOWN_REMAINING, var.set_countdown_remaining_sensor)
