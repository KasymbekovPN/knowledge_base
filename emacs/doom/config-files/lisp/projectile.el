;;; projectile.el --- Projectile configurations -*- lexical-binding: t; -*-

;;; Commentary:

;; Projectile configurations

;;; Code:

;;; Keep your code in the Linux file system (~/projects) rather than in /mnt/c — it’s significantly faster.
(setq projectile-project-search-path '(("~/projects" . 2)))

;;; projectile.el ends here

