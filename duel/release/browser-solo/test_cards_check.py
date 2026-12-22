import unittest
from unittest import mock

import cards_check


class CardsCheckTests(unittest.TestCase):
    def test_without_a_tool_the_check_is_not_run_and_never_passes(self):
        with mock.patch.object(cards_check.cdp_check, "find_chrome", return_value=None):
            self.assertEqual(cards_check.main([]), 2)
            self.assertEqual(cards_check.main(["--native"]), 2)
        with mock.patch.object(cards_check.cdp_check, "find_chrome", return_value="/x"), \
                mock.patch.object(cards_check.build_demo, "find_env", return_value=None):
            self.assertEqual(cards_check.main([]), 2)


if __name__ == "__main__":
    unittest.main()
