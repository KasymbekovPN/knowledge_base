;;; copy.el --- Copy functions -*- lexical-binding: t -*-

;;; Commentary:

;; Copy functions.

;;; Code:

(defun kapani/copy ()
  "Copy selection; without selection - current line."
  (interactive)
  (cond ((evil-visual-state-p) (call-interactively #'evil-yank))
        ((use-region-p) (kill-ring-save (region-beginning) (region-end)))
        (t (kill-ring-save (line-beginning-position) (line-beginning-position 2)))))

;;; copy.el ends here

