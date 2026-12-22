"""My plugin: the ESPHome side. This file stays this short: smart_display.register_plugin() reads the id, version,
tile memory and the screen's texts from the manifest and translations/ beside this folder (docs/FIRMWARE_API.md)."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import smart_display, switch, text
from esphome.const import CONF_ID

# The core component every Tessera screen has; the plugin API lives in it.
DEPENDENCIES = ["smart_display"]

desk_panel_ns = cg.esphome_ns.namespace("desk_panel")
DeskPanel = desk_panel_ns.class_("DeskPanel", cg.Component)

CONFIG_SCHEMA = cv.Schema({cv.GenerateID(): cv.declare_id(DeskPanel),
                           cv.Required("wide"): cv.use_id(switch.Switch),
                           cv.Required("ports"): cv.use_id(text.Text)}).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    cg.add(var.set_wide(await cg.get_variable(config["wide"])))
    cg.add(var.set_ports(await cg.get_variable(config["ports"])))
