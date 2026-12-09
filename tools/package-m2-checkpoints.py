"""Package M2 host exports as Android campaign checkpoint preferences."""
import argparse
import base64
from pathlib import Path
import xml.etree.ElementTree as ET


ACTS = (
    "01-after-opening",
    "02-seal-03",
    "03-seal-07",
    "04-seal-14",
    "05-before-susano",
)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("records", type=Path)
    parser.add_argument("output", type=Path, help="New directory for packaged checkpoints")
    args = parser.parse_args()

    checkpoints = {}
    for act in ACTS:
        payload = {record.name: record.read_bytes() for record in (args.records / act).iterdir()}
        if not {"fight", "opening", "world", "progress", "boss", "domain"} <= payload.keys():
            parser.error(f"{act} is missing required campaign records")
        if not all(payload.values()):
            parser.error(f"{act} contains an empty record")
        prefs = ET.Element("map")
        for key, record in sorted(payload.items()):
            ET.SubElement(prefs, "string", name=key).text = base64.b64encode(record).decode("ascii")
        ET.SubElement(prefs, "boolean", name="paused", value="false")
        ET.SubElement(prefs, "boolean", name="touchPlayer", value="true")
        ET.indent(prefs)
        checkpoints[act] = ET.tostring(prefs, encoding="utf-8", xml_declaration=True)

    args.output.mkdir()
    for act, xml in checkpoints.items():
        directory = args.output / act
        directory.mkdir()
        (directory / "market-campaign.xml").write_bytes(xml)


if __name__ == "__main__":
    main()
