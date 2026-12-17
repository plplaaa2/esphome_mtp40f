import esphome.codegen as cg
from esphome.components import uart

CODEOWNERS = ["@plplaaa2"]
DEPENDENCIES = ["uart"]

mtp40f_ns = cg.esphome_ns.namespace("mtp40f")
MTP40FComponent = mtp40f_ns.class_("MTP40FComponent", cg.PollingComponent, uart.UARTDevice)
