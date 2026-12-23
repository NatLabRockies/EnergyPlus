EnergyPlus Python API
=====================

For releases published to PyPI, install the engine and its Python bindings together
in a virtual environment on Linux x86-64.

.. code-block:: console

   $ pip install energyplus

Import the API in Python.

.. code-block:: python

   from energyplus.api import EnergyPlusAPI

   api = EnergyPlusAPI()

For desktop installations and CMake builds, use ``from pyenergyplus.api import EnergyPlusAPI``.

.. toctree::
   :maxdepth: 2
   :caption: Contents:

   state
   func
   runtime
   datatransfer

.. automodule:: energyplus.api
    :members:
    :undoc-members:
    :show-inheritance:
