import fnmatch
import json
import os
from pathlib import Path
import shutil
import sys

STATE_FILENAME = ".sync_state.json"
CONFIG_FILENAME = "sync_config.json"


def load_config(source_dir: Path) -> dict:
  config_file = source_dir / CONFIG_FILENAME
  default_config = {
      "exclude_dirs": [".git", "__pycache__", "node_modules", "venv", ".venv"],
      "exclude_files": ["*.tmp", "*.log", ".DS_Store", "Thumbs.db"],
  }

  # Création d'un fichier de config par défaut s'il n'existe pas
  if not config_file.exists():
    with open(config_file, "w", encoding="utf-8") as f:
      json.dump(default_config, f, indent=4, ensure_ascii=False)
    print(f"Fichier de configuration créé par défaut : {CONFIG_FILENAME}")
    return default_config

  try:
    with open(config_file, "r", encoding="utf-8") as f:
      data = json.load(f)
      return {
          "exclude_dirs": data.get("exclude_dirs", []),
          "exclude_files": data.get("exclude_files", []),
      }
  except json.JSONDecodeError:
    print(
        f"Erreur : {CONFIG_FILENAME} est mal formaté. Aucune exclusion"
        " appliquée."
    )
    return {"exclude_dirs": [], "exclude_files": []}


def is_excluded(name: str, rel_path: str, patterns: list) -> bool:
  """Vérifie si le nom exact ou le chemin relatif correspond à un motif d'exclusion."""
  for pattern in patterns:
    if fnmatch.fnmatch(name, pattern) or fnmatch.fnmatch(rel_path, pattern):
      return True
  return False


def sync_directory(target_dir_str: str):
  script_path = Path(__file__).resolve()
  source_dir = script_path.parent
  target_dir = Path(target_dir_str).resolve()

  if target_dir == source_dir or source_dir in target_dir.parents:
    print(
        "Erreur : Le dossier cible ne peut pas être le dossier source ou un de"
        " ses sous-dossiers."
    )
    sys.exit(1)

  # Chargement des règles d'exclusion
  config = load_config(source_dir)
  exclude_dirs = config["exclude_dirs"]
  exclude_files = config["exclude_files"]

  target_dir.mkdir(parents=True, exist_ok=True)

  state_file = target_dir / STATE_FILENAME
  if state_file.exists():
    try:
      with open(state_file, "r", encoding="utf-8") as f:
        state = json.load(f)
    except json.JSONDecodeError:
      state = {}
  else:
    state = {}

  new_state = {}
  copied_files = 0
  skipped_files = 0

  print(f"Source : {source_dir}")
  print(f"Cible  : {target_dir}\n")

  for root, dirs, files in os.walk(source_dir):
    root_path = Path(root)
    rel_dir = root_path.relative_to(source_dir)

    # Filtrage des sous-dossiers sur place (empêche os.walk d'y entrer)
    dirs[:] = [
        d
        for d in dirs
        if not is_excluded(d, (rel_dir / d).as_posix(), exclude_dirs)
    ]

    dest_dir = target_dir / rel_dir
    dest_dir.mkdir(parents=True, exist_ok=True)

    for file in files:
      src_file = root_path / file

      # Ignorer le script, le fichier de config et le fichier d'état
      if src_file == script_path or src_file.name in (
          STATE_FILENAME,
          CONFIG_FILENAME,
      ):
        continue

      rel_file_key = (rel_dir / file).as_posix()

      # Vérification des exclusions de fichiers
      if is_excluded(file, rel_file_key, exclude_files):
        continue

      # print(f"A copier : {src_file}")
      try:
          current_mtime = src_file.stat().st_mtime
          last_mtime = state.get(rel_file_key)

          if last_mtime is None or current_mtime > last_mtime:
            dest_file = dest_dir / file
            shutil.copy2(src_file, dest_file)
            print(f"[COPIÉ]  {rel_file_key} -> {dest_file}")
            copied_files += 1
          else:
            skipped_files += 1
      except Exception as e:
          print(f"Echec de la copie de {src_file}")

      new_state[rel_file_key] = current_mtime

  with open(state_file, "w", encoding="utf-8") as f:
    json.dump(new_state, f, indent=4, ensure_ascii=False)

  print(f"\nTerminé : {copied_files} copié(s), {skipped_files} ignoré(s).")


if __name__ == "__main__":
  if len(sys.argv) != 2:
    print(f"Usage : python {Path(__file__).name} <chemin_dossier_cible>")
    sys.exit(1)

  sync_directory(sys.argv[1])
