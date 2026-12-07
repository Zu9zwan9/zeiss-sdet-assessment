import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))


def before_scenario(context, scenario):
    from fake_epb import FakeEPB
    context.epb = FakeEPB()
