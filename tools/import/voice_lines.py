"""Turn the voice sheet (lines.csv) into rows for the voice table. No Unreal imports, so it is testable."""
import csv
import io

VOICE_FOLDER = "/Game/Ashin/Audio/Voice"


def asset_name(line_id):
    return "SW_Voice_" + line_id


def table_csv(sheet_text, file_names):
    """Return (line ids, CSV text for a data table of FAshinVoiceLine).

    Raises ValueError unless every line has its <id>.wav and every wav has its line.
    """
    rows = list(csv.DictReader(io.StringIO(sheet_text)))
    ids = [row["id"] for row in rows]
    recorded = {name.removesuffix(".wav") for name in file_names}
    if len(set(ids)) != len(ids):
        raise ValueError("line ids repeat")
    if set(ids) != recorded:
        raise ValueError("lines and files differ: " + ", ".join(sorted(set(ids) ^ recorded)))

    out = io.StringIO()
    writer = csv.writer(out, quoting=csv.QUOTE_ALL, lineterminator="\n")
    writer.writerow(["---", "Speaker", "Text", "Sound"])
    for row in rows:
        name = asset_name(row["id"])
        writer.writerow([row["id"], row["speaker"], row["text"], f"{VOICE_FOLDER}/{name}.{name}"])
    return ids, out.getvalue()
