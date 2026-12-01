;;; cut.el --- Keybindings for copy, cut and paste -*- lexical-binding: t; -*-

;;; Commentary:

;; Cut functions.

;;; Code:

(defun kapani/cut ()
  "Cut selection; without select - current line."
  (interactive)
  (cond ((evil-visual-state-p) (call-interactively #'evil-delete))
        ((use-region-p) (kill-region (region-beginning) (region-end)))
        (t (kill-whole-line))))

;;; cut.el ends here

