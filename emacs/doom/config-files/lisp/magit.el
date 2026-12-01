 ;;; magit.el --- Magit configurations -*- lexical-binding: t; -*-

;;; Commentary:

;; Magit configuration packge.

;;; Code:

(after! magit
  (setq magit-diff-refine-hunk t)
  ;; If the status section opens slowly, it means these parts are the most resource-intensive.
  (remove-hook 'magit-status-sections-hook #'magit-insert-tags-header))

;;; magit.el ends here
