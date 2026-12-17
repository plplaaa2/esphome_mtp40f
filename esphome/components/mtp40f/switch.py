import esphome.codegen as cg
from esphome.components import switch
import esphome.config_validation as cv

from . import MTP40FComponent, mtp40f_ns

CONF_MTP40F_ID = "mtp40f_id"
MTP40FSelfCalibrationSwitch = mtp40f_ns.class_("MTP40FSelfCalibrationSwitch", switch.Switch)

CONFIG_SCHEMA = switch.switch_schema(MTP40FSelfCalibrationSwitch).extend(
    {cv.Required(CONF_MTP40F_ID): cv.use_id(MTP40FComponent)}
)


async def to_code(config):
    parent = await cg.get_variable(config[CONF_MTP40F_ID])
    var = await switch.new_switch(config)
    cg.add(var.set_parent(parent))
