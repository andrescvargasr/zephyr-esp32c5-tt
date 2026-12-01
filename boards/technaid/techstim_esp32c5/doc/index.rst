.. zephyr:board:: techstim
   :board-description: Technaid TechStim stimulation and power nodes
   :board-url: https://www.technaid.com/
   :board-maintainer: Technaid S.L.
   :board-arch: riscv
   :board-soc: esp32c5
   :board-series: esp32c5

Overview
********

`Technaid TechStim`_ is a compact stimulation node based on the ESP32-C5 SoC. It
provides dual-band Wi-Fi 6, Bluetooth LE, and 802.15.4 (Zigbee/Thread) support,
along with USB-C for programming and debugging through USB Serial/JTAG.

The version 2 board is based on the Seeed Studio XIAO ESP32C5 design and adapts its
connector and GPIO layout for the TechStim hardware.

.. image:: img/techstim-node.webp
   :alt: TechStim node top view
   :align: center

.. image:: img/techstim-node-bottom.webp
   :alt: TechStim node bottom view
   :align: center

.. image:: img/techstim-pms.webp
   :alt: TechStim power top view
   :align: center

.. image:: img/techstim-pms-bottom.webp
   :alt: TechStim power bottom view
   :align: center

Hardware
********

The board uses an ESP32-C5-WROOM-1 module with 8 MB flash and 8 MB PSRAM.

.. include:: ../../../espressif/common/soc-esp32c5-features.rst
   :start-after: espressif-soc-esp32c5-features

Supported Features
==================

.. zephyr:board-supported-hw::

Connections and IOs
===================

The TechStim board uses the XIAO-compatible D0-D10 GPIO mapping:

.. rst-class:: rst-columns

- D0 : GPIO1
- D1 : GPIO0
- D2 : GPIO25
- D3 : GPIO7
- D4 : GPIO23
- D5 : GPIO24
- D6 : GPIO11
- D7 : GPIO12
- D8 : GPIO8
- D9 : GPIO9
- D10 : GPIO10

System Requirements
*******************

.. include:: ../../../espressif/common/system-requirements.rst
   :start-after: espressif-system-requirements

Programming and Debugging
*************************

.. zephyr:board-supported-runners::

.. include:: ../../../espressif/common/building-flashing.rst
   :start-after: espressif-building-flashing

Debugging
=========

.. include:: ../../../espressif/common/openocd-debugging.rst
   :start-after: espressif-openocd-debugging

References
**********

.. target-notes::

.. _`Technaid TechStim`: https://www.technaid.com/
