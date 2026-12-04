"""Original/native Door activation comparison with the shared typed admission."""
import sys
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
from compare import main
if __name__ == '__main__': main(activation=True)
