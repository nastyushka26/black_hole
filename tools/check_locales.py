"""Проверка файлов локализации locales/*.json.

Эталон — en.json (язык по умолчанию, ТЗ 5.5.1). Для каждого другого языка
проверяется, что:
  * файл — корректный JSON в UTF-8;
  * набор ключей и структура совпадают с эталоном (нет лишних и пропущенных);
  * длины массивов совпадают;
  * плейсхолдеры {name} в строках совпадают;
  * нет пустых строк;
  * присутствуют все коды сообщений из ТЗ 5.5.7.

Запуск (только стандартная библиотека Python 3.8+):
    python tools/check_locales.py
Код возврата 0 — ошибок нет, 1 — найдены ошибки.
"""
import json
import re
import sys
from pathlib import Path

LOCALES_DIR = Path(__file__).resolve().parent.parent / "locales"
REFERENCE = "en"
REQUIRED_MESSAGES = ["I_HORIZON_CROSSED", "I_SIMULATION_COMPLETE", "W_LOW_FPS", "E_GENERIC"]
REQUIRED_META = ["code", "name", "native_name", "schema_version"]
PLACEHOLDER = re.compile(r"\{([a-z_]+)\}")


def compare(ref, other, path, errors):
    if type(ref) is not type(other):
        errors.append(f"{path}: тип {type(other).__name__}, ожидается {type(ref).__name__}")
        return
    if isinstance(ref, dict):
        for key in ref:
            if key not in other:
                errors.append(f"{path}.{key}: ключ отсутствует")
        for key in other:
            if key not in ref:
                errors.append(f"{path}.{key}: лишний ключ (нет в {REFERENCE}.json)")
        for key in ref:
            if key in other and key != "_meta":
                compare(ref[key], other[key], f"{path}.{key}", errors)
    elif isinstance(ref, list):
        if len(ref) != len(other):
            errors.append(f"{path}: {len(other)} элементов, ожидается {len(ref)}")
        for i, (a, b) in enumerate(zip(ref, other)):
            compare(a, b, f"{path}[{i}]", errors)
    elif isinstance(ref, str):
        if not other.strip():
            errors.append(f"{path}: пустая строка")
        if set(PLACEHOLDER.findall(ref)) != set(PLACEHOLDER.findall(other)):
            errors.append(f"{path}: плейсхолдеры {sorted(set(PLACEHOLDER.findall(other)))}, "
                          f"ожидаются {sorted(set(PLACEHOLDER.findall(ref)))}")


def load(path, errors):
    try:
        raw = path.read_bytes()
        if raw.startswith(b"\xef\xbb\xbf"):
            errors.append(f"{path.name}: файл сохранён с BOM, нужен UTF-8 без BOM")
            raw = raw[3:]
        return json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        errors.append(f"{path.name}: не удалось прочитать JSON: {exc}")
        return None


def main():
    files = sorted(LOCALES_DIR.glob("*.json"))
    all_errors = {}
    ref_path = LOCALES_DIR / f"{REFERENCE}.json"
    ref_errors = []
    ref = load(ref_path, ref_errors)
    if ref is None:
        print("\n".join(ref_errors))
        return 1

    for path in files:
        errors = []
        data = ref if path == ref_path else load(path, errors)
        if data is not None:
            meta = data.get("_meta", {})
            for field in REQUIRED_META:
                if field not in meta:
                    errors.append(f"_meta.{field}: отсутствует")
            if meta.get("code") != path.stem:
                errors.append(f"_meta.code = {meta.get('code')!r}, должен совпадать с именем файла {path.stem!r}")
            for code in REQUIRED_MESSAGES:
                if code not in data.get("messages", {}):
                    errors.append(f"messages.{code}: отсутствует (ТЗ 5.5.7)")
            if path != ref_path:
                compare(ref, data, path.stem, errors)
        all_errors[path.name] = errors

    failed = False
    for name, errors in all_errors.items():
        if errors:
            failed = True
            print(f"[FAIL] {name}")
            for err in errors:
                print(f"    - {err}")
        else:
            print(f"[ OK ] {name}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
