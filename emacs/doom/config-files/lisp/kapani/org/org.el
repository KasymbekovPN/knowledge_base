;;; org.el --- Org functions -*- lexical-binding: t; -*-

;;; Commentary:

;; Org functions

;;; Code:

(defun kapani/org-toggle-pretty ()
  "Toggle Org pretty display (bullets, hidden markup) in the current buffer."
  (interactive)
  (let ((enable (not (bound-and-true-p kapani--org-pretty-off))))
    ;; heading and list icons — which mode is currently set
    (dolist (mode '(org-modern-mode org-superstart-mode))
      (when (fboundp mode)
        (funcall mode (if enable -1 1))))
    ;; hiding *bold*, /italics/, etc.
    (setq-local org-hide-emphasis-markers (not enable))
    (setq-local kapani--org-pretty-off enable)
    (font-lock-flush)
    (message "Org pretty: %s" (if enable "off" "on"))))

;; (defun kapani/org-toggle-pretty ()
;;   "Toggle Org pretty display (bullets, hidden markup) in the current buffer."
;;   (interactive)
;;   (let ((enable (not (bound-and-true-p kapani--org-pretty-off))))
;;     ;; значки заголовков и списков — какой из режимов установлен
;;     (dolist (mode '(org-modern-mode org-superstar-mode))
;;       (when (fboundp mode)
;;         (funcall mode (if enable -1 1))))
;;     ;; скрытие *жирного*, /курсива/ и т.п.
;;     (setq-local org-hide-emphasis-markers (not enable))
;;     (setq-local kapani--org-pretty-off enable)
;;     (font-lock-flush)
;;     (message "Org pretty: %s" (if enable "off" "on"))))

;;; org.el ends here
