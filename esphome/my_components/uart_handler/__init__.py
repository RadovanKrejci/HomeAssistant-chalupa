import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart, sensor, switch as switch_comp, climate as climate_comp
from esphome.const import CONF_ID

DEPENDENCIES = ["uart"]

uart_handler_ns = cg.esphome_ns.namespace("uart_handler")
UARTHandler = uart_handler_ns.class_("UARTHandler", cg.Component, uart.UARTDevice)

CONF_TARGETS = "targets"
CONF_INPUTS  = "inputs"

# Accept grouped IDs instead of many top-level keys
TARGETS_SCHEMA = cv.Schema({
    cv.Optional("TT1"): cv.use_id(climate_comp.Climate),
    cv.Optional("TT2"): cv.use_id(climate_comp.Climate),
    cv.Optional("AF"):  cv.use_id(switch_comp.Switch),
})

INPUTS_SCHEMA = cv.Schema({
    cv.Optional("T1"):  cv.use_id(sensor.Sensor),
    cv.Optional("T2"):  cv.use_id(sensor.Sensor),
    cv.Optional("H1"):  cv.use_id(sensor.Sensor),
    cv.Optional("H2"):  cv.use_id(sensor.Sensor),
    cv.Optional("WT1"): cv.use_id(sensor.Sensor),
    cv.Optional("WT2"): cv.use_id(sensor.Sensor),
})

CONFIG_SCHEMA = (
    cv.Schema({
        cv.GenerateID(CONF_ID): cv.declare_id(UARTHandler),
        cv.Optional(CONF_TARGETS, default={}): TARGETS_SCHEMA,
        cv.Optional(CONF_INPUTS,  default={}): INPUTS_SCHEMA,
    })
    .extend(uart.UART_DEVICE_SCHEMA)   # provides uart_id
    .extend(cv.COMPONENT_SCHEMA)
)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)

    # Wire targets (bidirectional)
    targets = config.get(CONF_TARGETS, {})
    if "TT1" in targets:
        tt1 = await cg.get_variable(targets["TT1"])
        cg.add(var.set_tt1(tt1))
    if "TT2" in targets:
        tt2 = await cg.get_variable(targets["TT2"])
        cg.add(var.set_tt2(tt2))
    if "AF" in targets:
        af = await cg.get_variable(targets["AF"])
        cg.add(var.set_af_switch(af))

    # Wire inputs (Arduino -> HA)
    inputs = config.get(CONF_INPUTS, {})
    for key, setter in [
        ("T1",  var.set_t1),
        ("T2",  var.set_t2),
        ("H1",  var.set_h1),
        ("H2",  var.set_h2),
        ("WT1", var.set_wt1),
        ("WT2", var.set_wt2),
    ]:
        if key in inputs:
            ent = await cg.get_variable(inputs[key])
            cg.add(setter(ent))
