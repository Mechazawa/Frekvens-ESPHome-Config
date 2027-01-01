import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_HEIGHT, CONF_ID, CONF_WIDTH

DEPENDENCIES = ["display"]

game_of_life_ns = cg.esphome_ns.namespace("game_of_life")
GameOfLife = game_of_life_ns.class_("GameOfLife", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(GameOfLife),
        cv.Optional(CONF_WIDTH, default=16): cv.int_range(min=1, max=64),
        cv.Optional(CONF_HEIGHT, default=16): cv.int_range(min=1, max=64),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    cg.add(var.set_dimensions(config[CONF_WIDTH], config[CONF_HEIGHT]))
