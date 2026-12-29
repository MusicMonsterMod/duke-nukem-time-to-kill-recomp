"""D24N: file calls that wait for other programs. Windows refuses to move, delete
or write a file while another program has it open, and antivirus, search and
backup programs open every new file for a moment. Everything the setup, the
launcher and the settings do to a file that may already exist goes through here
(tests/local/test_held_files.py keeps it so). Elsewhere these are the plain calls."""
import errno
import os
from pathlib import Path
import shutil
import time

LIMIT = 20      # seconds; a setup, which shows that it is busy, waits longer


def in_use(error):
    """Whether Windows refused a file call because of another program. open() keeps
    only the C error number, so a plain "permission denied" counts there too."""
    code = getattr(error, 'winerror', None)
    return code in (5, 32, 33, 1224) if code else os.name == 'nt' and error.errno == errno.EACCES


def patient(call, *arguments, limit=None):
    """The call, again and again for as long as another program is in the way."""
    end = time.monotonic() + (limit or LIMIT)
    while True:
        try:
            return call(*arguments)
        except OSError as e:
            if not in_use(e) or time.monotonic() > end:
                raise
            time.sleep(0.1)


def replace(source, target):
    patient(os.replace, source, target)


def write(path, text):
    patient(lambda: Path(path).write_text(text, encoding='utf-8'))


def write_bytes(path, data):
    patient(lambda: Path(path).write_bytes(data))


def copy(source, target):
    patient(shutil.copyfile, source, target)


def copy_kept(source, target):
    """With its time and mode."""
    patient(shutil.copy2, source, target)


def copy_tree(source, target, copy_function=copy):
    patient(lambda: shutil.copytree(source, target, copy_function=copy_function, dirs_exist_ok=True))


def unlink(path):
    patient(lambda: Path(path).unlink(missing_ok=True))


def make_folder(path):
    """A name just deleted stays taken until the last program lets go of it."""
    patient(lambda: Path(path).mkdir(parents=True, exist_ok=True))


def remove_tree(path, needed=True):
    """`needed`: whether what cannot be deleted is an error, or may stay."""
    if not os.path.isdir(path):
        return
    try:
        patient(shutil.rmtree, path)
    except OSError:
        if needed:
            raise
        shutil.rmtree(path, ignore_errors=True)
