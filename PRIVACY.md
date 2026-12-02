## 0. Purpose and Status / Propósito y Estado

| English | Español |
| :--- | :--- |
| This file is an **engineering and transparency specification** describing how DEPSY handles personal data and how full deletion is intended to work. It is **not** a legally binding Privacy Policy, nor a Data Processing Agreement (DPA). Where this file conflicts with the public Privacy Policy or a signed DPA, the Privacy Policy and DPA prevail. | Este archivo es una **especificación técnica y de transparencia** que describe cómo DEPSY trata los datos personales y cómo se pretende que funcione la eliminación total. **No** es una Política de Privacidad legalmente vinculante ni un Contrato de Encargado de Tratamiento (DPA). En caso de conflicto con la Política de Privacidad pública o un DPA firmado, prevalecen la Política de Privacidad y el DPA. |
| **Implementation status:** The deletion pipeline described in §4 is **planned / to be defined**. Sections marked `[PLANNED]` are not yet operational. | **Estado de implementación:** El proceso de eliminación descrito en §4 está **planificado / a definir**. Las secciones marcadas `[PLANNED]` aún no están operativas. |

---

## 1. Roles / Roles

| English | Español |
| :--- | :--- |
| **DEPSY is a B2B platform** for businesses to run their online stores. The only account holders are the **business entities** themselves. DEPSY does **not** create end-user accounts for the customers of those businesses. | **DEPSY es una plataforma B2B** para que las empresas gestionen sus tiendas online. Los únicos titulares de cuentas son las **entidades comerciales** mismas. DEPSY **no** crea cuentas de usuario final para los clientes de esas empresas. |
| Therefore, DEPSY acts primarily as a **data controller** for the business-account data it holds (company name, contact person, login credentials, billing contact). DEPSY does **not** process end-consumer personal data on behalf of its business customers in the current design. | Por lo tanto, DEPSY actúa principalmente como **responsable del tratamiento** de los datos de las cuentas comerciales que posee (nombre de la empresa, persona de contacto, credenciales de acceso, contacto de facturación). DEPSY **no** trata datos personales de consumidores finales en nombre de sus clientes comerciales en el diseño actual. |
| **No special-category data** is stored: no health, biometric, financial account numbers, or payment card data. **Payments are handled off-site** by the merchant's own payment provider. | **No se almacenan datos de categorías especiales:** ni salud, biometría, números de cuentas financieras ni datos de tarjetas de pago. **Los pagos se gestionan fuera del sitio** por el proveedor de pagos propio del comerciante. |

> **Legal note (Argentina):** Ley 25.326 applies to "personal data" referring to *personas físicas o de existencia ideal determinadas o determinables* — including legal entities. Because your customers are businesses but their contact persons are individuals, both the business and the individual contact data fall within scope.

---

## 2. Data Inventory / Inventario de Datos

| Data element / Elemento | Where stored / Dónde se almacena | Purpose / Finalidad | Retention / Retención | Notes / Notas |
| :--- | :--- | :--- | :--- | :--- |
| Business account name, contact person, email, phone | SQLite database on Linode host machine | Account management, support, service delivery | Until account closure + `[X]` days | `[PLANNED]` define exact days |
| Login credentials (hashed password / OAuth identifier) | SQLite | Authentication | Until account closure | Never stored in plain text |
| Billing / invoicing records | SQLite + `[accounting records]` | Tax and accounting compliance | **5 years minimum** after fiscal prescription (≈ 11 years for registered taxpayers) per ARCA guidance | Legal retention exception — see §5 |
| Uploaded store files (images, assets) | **Linode host machine** (local filesystem) | Service delivery | Until tenant deletion cascade | `[PLANNED]` cascade deletion |
| Application logs | Linode host machine | Security, debugging | **Monthly** (current practice) | `[PLANNED]` formalise redaction |
| Analytics / visitor metrics | Self-hosted, built on GPLv3 tools | Product improvement | **Monthly** | **Fully anonymised**: no IP addresses, no user agents, no fingerprinting |
| Backups | Linode host machine / `[backup location]` | Disaster recovery | **Monthly** retention | `[PLANNED]` tombstone strategy for restore safety |
| Payment data | **Not stored by DEPSY** | — | — | Handled off-site by merchant |

> **Database note:** SQLite means all personal data sits in a single file on the Linode host machine. Deletion and backup strategy must account for **file-level copies** and any Linode snapshot features you use.

---

## 3. Sub-processors / Subencargados

| Sub-processor / Subencargado | Data shared / Datos compartidos | Deletion mechanism / Mecanismo de eliminación | Verified? / ¿Verificado? |
| :--- | :--- | :--- | :--- |
| **Linode (hosting)** | All data at rest on the host machine | DEPSY deletes locally; Linode backups/snapshots must be purged per Linode policy | `[PLANNED]` confirm |
| Self-hosted analytics (GPLv3) | Anonymised metrics only | Local purge on DEPSY infrastructure | N/A — no third party |
| **No payment processor** (off-site) | None | — | — |
| **No CDN, no CRM, no external email marketing tool** currently listed | — | — | — |

> **Rule:** No new sub-processor may touch personal data without a row here and a tested deletion path.

---

## 4. Deletion Lifecycle / Ciclo de Eliminación

> **Status:** `[PLANNED]` — the pipeline below is the **target design**, not yet implemented. Until §6 tests pass, this section must be read as an engineering specification.

### 4.1 Triggers / Disparadores

| Trigger | English | Español |
| :--- | :--- | :--- |
| Account closure | Business asks to close its DEPSY account | La empresa solicita cerrar su cuenta de DEPSY |
| Erasure request | A contact person exercises their right to suppression under Ley 25.326 | Una persona de contacto ejerce su derecho de supresión conforme a la Ley 25.326 |
| Contract termination | B2B contract ends | Finaliza el contrato B2B |

### 4.2 Target pipeline / Proceso objetivo `[PLANNED]`

```
on deletion_request(tenant_id):
    verify_identity(request)                 # §4.5
    mark_soft_deleted(tenant_id)             # immediate
    enqueue(hard_delete_job, run_at = now + [X] days)

on hard_delete_job(tenant_id):
    # SQLite
    db.delete_cascade(tenant_id)             # business account + contacts + files_meta
    # Linode local filesystem
    fs.delete_dir(f"/path/to/uploads/{tenant_id}/")
    # Self-hosted analytics
    analytics.purge_tenant(tenant_id)
    # Logs
    logs.redact(tenant_id)                   # or wait out monthly retention
    # Backups / snapshots
    backups.mark_tombstone(tenant_id)        # prevent resurrection on restore
    audit_log.append(deletion_completed, tenant_id, timestamp, actor)
```

### 4.3 Backups and logs / Copias de seguridad y registros

| English | Español |
| :--- | :--- |
| **Backups:** Monthly retention. A `deleted_tenants` **tombstone table** must be maintained so that restoring a backup cannot resurrect erased data. `[PLANNED]` | **Copias de seguridad:** Retención mensual. Debe mantenerse una **tabla de lápidas** (`deleted_tenants`) para que restaurar una copia no resucite datos eliminados. `[PLANNED]` |
| **Logs:** Retained monthly. Personal data should be redacted at write time where feasible, or aged out within the monthly window. `[PLANNED]` formalise. | **Registros:** Retención mensual. Los datos personales deben redactarse al momento de escritura cuando sea posible, o eliminarse dentro de la ventana mensual. `[PLANNED]` formalizar. |

### 4.4 Identity verification / Verificación de identidad

| English | Español |
| :--- | :--- |
| **Current practice:** Direct conversation with the customer and manual deletion of their table. **Target practice `[PLANNED]`:** re-authentication or signed-link verification before any deletion request is executed. Never delete on an unverified request. | **Práctica actual:** Conversación directa con el cliente y eliminación manual de su tabla. **Práctica objetivo `[PLANNED]`:** reautenticación o verificación por enlace firmado antes de ejecutar cualquier solicitud de eliminación. Nunca eliminar ante una solicitud no verificada. |

---

## 5. Legal Retention Exceptions / Excepciones Legales de Conservación

| Data / Dato | Retention period / Plazo | Legal basis / Base legal | Who can override / Quién puede autorizar |
| :--- | :--- | :--- | :--- |
| Invoices / tax records / facturas y registros fiscales | **At least 5 years after fiscal prescription**; approximately **11 years** for registered taxpayers per ARCA / Decreto 1397/1979 art. 48 | Legal obligation (Argentina tax law) | `[CEO / finance lead]` |
| Active litigation hold / medida cautelar | Until hold lifted / hasta que se levante | Legal obligation | Legal counsel |

> When an exception applies, delete everything **except** the legally required fields and inform the requester that a legal retention obligation prevents full erasure of those specific records.

---

## 6. Verification and Testing / Verificación y Pruebas

> **Status: aspirational.** The tests below are the target standard. Mark each as `PASS` only once actually executed.

- [ ] **Quarterly synthetic deletion test:** create a dummy business account with a contact, an uploaded file, a log entry, and an analytics event; run the pipeline; verify zero residual records in SQLite, filesystem, logs, analytics, and backups.
- [ ] **Restore test:** restore a monthly backup taken before deletion and confirm the tombstone prevents resurrection.
- [ ] **Log redaction test:** grep logs for a test tenant ID post-deletion.
- [ ] **Linode snapshot test:** confirm Linode-side snapshots do not retain deleted data beyond the stated window.

Record results in `[deletion-test-log.md]` or your ticketing system.

---

## 7. Timelines / Plazos

| Request type / Tipo de solicitud | Target / Objetivo | Statutory max / Máximo legal |
| :--- | :--- | :--- |
| Account closure / Cierre de cuenta | Immediate soft-delete; hard-delete + `[X]` days | — |
| Ley 25.326 suppression request / Solicitud de supresión | `[X]` days | `[Confirm with counsel — Ley 25.326 sets a short response window]` |
| Customer instruction (B2B contract) / Instrucción del cliente | Per contract / Según contrato | Per contract |

---

## 8. Security Measures / Medidas de Seguridad

| English | Español |
| :--- | :--- |
| Ley 25.326 requires the data controller to adopt **technical and organisational measures** necessary to guarantee the security and confidentiality of personal data, preventing adulteration, loss, unauthorised consultation or processing. DEPSY's current controls include: | La Ley 25.326 exige que el responsable del tratamiento adopte las **medidas técnicas y organizativas** necesarias para garantizar la seguridad y confidencialidad de los datos personales, evitando su adulteración, pérdida, consulta o tratamiento no autorizado. Los controles actuales de DEPSY incluyen: |
| • Self-hosted infrastructure on Linode (no third-party SaaS data processors). | • Infraestructura autoalojada en Linode (sin procesadores SaaS de datos de terceros). |
| • SQLite database on a controlled host machine. | • Base de datos SQLite en una máquina host controlada. |
| • No storage of visitor IPs, user agents, or fingerprints. | • No almacenamiento de IPs de visitantes, user agents ni huellas digitales. |
| • Payments handled off-site — no card data touches DEPSY. | • Pagos gestionados fuera del sitio — ningún dato de tarjeta pasa por DEPSY. |
| • `[PLANNED]` formal access controls, audit logging, and encryption-at-rest documentation. | • `[PLANNED]` documentar controles de acceso formales, registro de auditoría y cifrado en reposo. |

---

## 9. Breach Notification / Notificación de Incidentes

| English | Español |
| :--- | :--- |
| Under the current Ley 25.326 framework and recent reform proposals, the controller must notify the **Agency for Access to Public Information (AAIP)** of a security incident **without undue delay and, where possible, within 72 hours** of becoming aware, unless the breach is unlikely to pose a risk to data subjects' rights. DEPSY's breach response process is `[PLANNED]` and should be documented separately. | Conforme al marco actual de la Ley 25.326 y las propuestas de reforma recientes, el responsable debe notificar a la **Agencia de Acceso a la Información Pública (AAIP)** un incidente de seguridad **sin dilación indebida y, de ser posible, dentro de las 72 horas** de tomar conocimiento, salvo que la violación sea improbable que constituya un riesgo para los derechos de los titulares. El proceso de respuesta a incidentes de DEPSY está `[PLANNED]` y debe documentarse por separado. |

---

## 10. Registration with the AAIP / Registro ante la AAIP

| English | Español |
| :--- | :--- |
| Any personal database must be **registered with the Agency for Access to Public Information (AAIP)** under Ley 25.326 art. 21. Registration requires, among other things: the name and domicile of the person in charge, the purpose of the database, the nature of the personal data, security measures, and the **data retention period**. DEPSY's registration status: `[TO BE COMPLETED]`. | Toda base de datos personal debe estar **inscripta ante la Agencia de Acceso a la Información Pública (AAIP)** conforme al art. 21 de la Ley 25.326. La inscripción requiere, entre otros: nombre y domicilio del responsable, finalidad de la base, naturaleza de los datos personales, medidas de seguridad y el **plazo de conservación de los datos**. Estado de inscripción de DEPSY: `[A COMPLETAR]`. |

---

## 11. Contact and Change Log / Contacto y Registro de Cambios

| English | Español |
| :--- | :--- |
| **Data protection contact:** `Fer & Jo LF_RJ.data@protonmail.com` — handled by the two founders. | **Contacto de protección de datos:** `Fer & Jo LF_RJ.data@protonmail.com` — gestionado por los dos fundadores. |
| **No DPO appointed** (two-person team). This should be reviewed if DEPSY grows or processes special-category data. | **Sin DPO designado** (equipo de dos personas). Esto debe revisarse si DEPSY crece o trata datos de categorías especiales. |

| Date | Change | Author |
| :--- | :--- | :--- |
| `[2026-12-02]` | Initial draft | `Jose Rios` |

---
