"""The GTE GPS Splitter's identity: its name and version, as GTE Core reports them."""

import sys

import pytest
from gte_project import CORE, PROJECT

sys.path.insert(0, str(CORE / "scripts"))
from gte_version import version  # noqa: E402

pytestmark = pytest.mark.instrument1


def test_gps_splitter_idn(scpi):
    """Asks for *IDN?: it names the Instrument "GTE GPS Splitter" and gives this repo's
    version as git gives it, such as v1.0.0_dev1a2b3c4.

    Core's test_idn checks the reply's form. This checks the name as a fixed string, and
    the version is worked out from this repo's git by Core's scheme
    (scripts/gte_version.py), not read from the build, so a firmware built without
    instrument_version.py, or from another repo, fails.
    """
    _maker, name, _serial, fw_version = scpi.query("*IDN?").split(",")
    assert name == "GTE GPS Splitter"
    assert fw_version == version(PROJECT)
