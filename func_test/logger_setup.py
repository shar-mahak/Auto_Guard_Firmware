import logging


class TestConfig:
    TARGET_MAC = "C8:04:8F:D9:85:BE"
    LOG_FILE = "test_results.log"
    LOG_LEVEL = logging.INFO
    TIMEOUT_SECONDS = 30
    RETRY_ATTEMPTS = 3


def setup_logging():
    logging.basicConfig(
        level=TestConfig.LOG_LEVEL,
        format='%(asctime)s - %(name)s - %(levelname)s - %(message)s',
        handlers=[
            logging.FileHandler(TestConfig.LOG_FILE),
            logging.StreamHandler()
        ]
    )
    return logging.getLogger(__name__)
