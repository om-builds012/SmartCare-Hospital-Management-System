#include "ModuleSpecs.h"

const QList<ViewSpec> &viewSpecs()
{
    static const QString patient = "patient_id|Patient*|ref:patients";
    static const QString doctor = "doctor_id|Doctor*|doctor";
    static const QList<ViewSpec> specs = {
        { "doctors", "doctors", "Doctors", "doctors",
          "*,profiles(full_name,phone),departments(department_name)", "created_at.desc",
          { "Name=profiles.full_name", "Specialization=specialization", "Department=departments.department_name",
            "Available=is_available", "Fee=consultation_fee", "Qualification=qualification",
            "License=license_number", "Phone=profiles.phone" },
          "ARDNLPC", "A", "A",
          { "profile_id|Doctor account*|ref:doctor_profiles", "department_id|Department|ref:departments",
            "specialization|Specialization*|text", "qualification|Qualification|text",
            "license_number|License number|text", "consultation_fee|Consultation fee|money", "is_available|Available|bool" },
          { "department_id|Department|ref:departments", "specialization|Specialization*|text",
            "qualification|Qualification|text", "license_number|License number|text",
            "consultation_fee|Consultation fee|money", "is_available|Available|bool" }, {}, {} },

        { "departments", "departments", "Departments", "departments", "*", "department_name.asc",
          { "Name=department_name", "Location=location", "Active=is_active", "Description=description" },
          "ARDNLPC", "A", "A",
          { "department_name|Name*|text", "location|Location|text", "description|Description|text", "is_active|Active|bool" },
          { "department_name|Name*|text", "location|Location|text", "description|Description|text", "is_active|Active|bool" }, {}, {} },

        { "appointments", "appointments", "Appointments", "appointments",
          "*,patients(full_name,patient_code),doctors(specialization,profiles(full_name)),departments(department_name)",
          "appointment_date.desc",
          { "Date and time=appointment_date", "Patient=patients.full_name", "Doctor=doctors.profiles.full_name",
            "Status=status", "Department=departments.department_name", "Reason=reason", "Patient ID=patients.patient_code" },
          "ARDN", "AR", "ARD",
          { patient, "department_id|Department|ref:departments", "doctor_id|Doctor*|ref:doctors",
            "appointment_date|Date and time* (YYYY-MM-DD HH:MM)|datetime", "reason|Reason|text" },
          { "appointment_date|New date and time* (YYYY-MM-DD HH:MM)|datetime", "reason|Reason|text" },
          { "Confirm|ARD|scheduled|status=confirmed", "Mark completed|ARD|scheduled,confirmed|status=completed",
            "Mark no show|ARD|scheduled,confirmed|status=no_show", "Cancel appointment|ARD|scheduled,confirmed|status=cancelled" },
          { "scheduled", "confirmed", "completed", "cancelled", "no_show" } },

        { "records", "opd", "Medical records", "medical_records",
          "*,patients(full_name),doctors(profiles(full_name))", "recorded_at.desc",
          { "Recorded=recorded_at", "Patient=patients.full_name", "Doctor=doctors.profiles.full_name",
            "Diagnosis=diagnosis", "Treatment=treatment", "Symptoms=symptoms", "Notes=notes" },
          "AD", "AD", "AD",
          { patient, doctor, "symptoms|Symptoms|text", "diagnosis|Diagnosis*|text", "treatment|Treatment|text", "notes|Notes|text" },
          { "symptoms|Symptoms|text", "diagnosis|Diagnosis*|text", "treatment|Treatment|text", "notes|Notes|text" }, {}, {} },

        { "prescriptions", "opd", "Prescriptions", "prescriptions",
          "*,patients(full_name),doctors(profiles(full_name)),prescription_items(medicine_name,dosage,frequency,duration,quantity,instructions)",
          "prescribed_at.desc",
          { "Prescribed=prescribed_at", "Patient=patients.full_name", "Doctor=doctors.profiles.full_name", "Status=status",
            "Medicines=prescription_items", "Instructions=instructions" },
          "AD", "AD", "",
          { patient, doctor, "instructions|General instructions|text" }, {},
          { "Add medicine|AD|active|+medicine:prescription_id", "Cancel prescription|AD|active|status=cancelled" },
          { "active", "dispensed", "cancelled" } },

        { "dispensing", "pharmacy", "Dispensing", "prescriptions",
          "*,patients(full_name),doctors(profiles(full_name)),prescription_items(medicine_name,dosage,frequency,duration,quantity,instructions)",
          "prescribed_at.desc",
          { "Prescribed=prescribed_at", "Patient=patients.full_name", "Doctor=doctors.profiles.full_name", "Status=status",
            "Medicines=prescription_items", "Instructions=instructions", "Dispensed=dispensed_at" },
          "AP", "", "", {}, {}, { "Mark dispensed|AP|active|status=dispensed" }, { "active", "dispensed", "cancelled" } },

        { "orders", "laboratory", "Lab orders", "lab_orders",
          "*,patients(full_name),doctors(profiles(full_name)),lab_order_items(result,lab_tests(test_name))", "ordered_at.desc",
          { "Ordered=ordered_at", "Patient=patients.full_name", "Doctor=doctors.profiles.full_name", "Status=status",
            "Tests and results=lab_order_items" },
          "ADL", "AD", "",
          { patient, doctor, "medical_record_id|Medical record|ref:medical_records" }, {},
          { "Add test|ADL|requested,sample_collected|+test:lab_order_id",
            "Sample collected|AL|requested|status=sample_collected", "Start processing|AL|sample_collected|status=processing",
            "Mark completed|AL|processing|status=completed", "Cancel order|AL|requested|status=cancelled" },
          { "requested", "sample_collected", "processing", "completed", "cancelled" } },

        { "results", "laboratory", "Results", "lab_order_items",
          "*,lab_tests(test_name),lab_orders(ordered_at,patients(full_name))", "completed_at.desc.nullsfirst",
          { "Patient=lab_orders.patients.full_name", "Test=lab_tests.test_name", "Result=result",
            "Completed=completed_at", "Remarks=remarks", "Ordered=lab_orders.ordered_at" },
          "ADL", "", "AL", {}, { "result|Result*|text", "remarks|Remarks|text" }, {}, {} },

        { "tests", "laboratory", "Test catalogue", "lab_tests", "*", "test_name.asc",
          { "Test=test_name", "Price=price", "Active=is_active", "Description=description" },
          "ADNL", "A", "A",
          { "test_name|Test name*|text", "price|Price*|money", "description|Description|text", "is_active|Active|bool" },
          { "test_name|Test name*|text", "price|Price*|money", "description|Description|text", "is_active|Active|bool" }, {}, {} },

        { "beds", "beds", "Beds", "beds", "*,wards(ward_name)", "bed_number.asc",
          { "Bed=bed_number", "Ward=wards.ward_name", "Type=bed_type", "Status=status", "Daily charge=daily_charge" },
          "ADNR", "A", "A",
          { "ward_id|Ward*|ref:wards", "bed_number|Bed number*|text", "bed_type|Bed type|text", "daily_charge|Daily charge|money" },
          { "bed_number|Bed number*|text", "bed_type|Bed type|text", "daily_charge|Daily charge|money" },
          { "Set maintenance|A|available|status=maintenance", "Set available|A|maintenance|status=available" },
          { "available", "occupied", "maintenance" } },

        { "wards", "beds", "Wards", "wards", "*", "ward_name.asc",
          { "Ward=ward_name", "Type=ward_type", "Floor=floor_number", "Description=description" },
          "ADNR", "A", "A",
          { "ward_name|Ward name*|text", "ward_type|Ward type|text", "floor_number|Floor|int", "description|Description|text" },
          { "ward_name|Ward name*|text", "ward_type|Ward type|text", "floor_number|Floor|int", "description|Description|text" }, {}, {} },

        { "admissions", "ipd", "Admissions", "admissions",
          "*,patients(full_name),doctors(profiles(full_name)),beds(bed_number,wards(ward_name))", "admission_date.desc",
          { "Admitted=admission_date", "Patient=patients.full_name", "Ward=beds.wards.ward_name", "Bed=beds.bed_number",
            "Status=status", "Doctor=doctors.profiles.full_name", "Reason=admission_reason", "Discharged=discharge_date" },
          "ADNR", "ADR", "ADN",
          { patient, doctor, "bed_id|Available bed*|ref:beds", "admission_reason|Reason|text" },
          { "bed_id|Move to bed*|ref:beds", "admission_reason|Reason|text" },
          { "Discharge|ADN|admitted|status=discharged" }, { "admitted", "discharged" } },

        { "emergency", "emergency", "Emergency cases", "emergency_cases",
          "*,patients(full_name),doctors(profiles(full_name))", "arrival_time.desc",
          { "Arrived=arrival_time", "Patient=patients.full_name", "Triage=triage_level", "Status=status",
            "Doctor=doctors.profiles.full_name", "Complaint=chief_complaint" },
          "ADNR", "ANR", "ADN",
          { "patient_id|Patient|ref:patients", "triage_level|Triage level*|choice:critical,high,medium,low",
            "chief_complaint|Chief complaint*|text", "assigned_doctor_id|Assigned doctor|ref:doctors" },
          { "patient_id|Patient|ref:patients", "triage_level|Triage level*|choice:critical,high,medium,low",
            "status|Status*|choice:open,under_treatment,admitted,discharged",
            "chief_complaint|Chief complaint*|text", "assigned_doctor_id|Assigned doctor|ref:doctors" }, {},
          { "open", "under_treatment", "admitted", "discharged" } },

        { "invoices", "billing", "Invoices", "invoices",
          "*,patients(full_name),invoice_items(description,quantity,unit_price,amount),payments(amount,payment_method,payment_reference,status)",
          "issued_at.desc",
          { "Invoice=invoice_number", "Patient=patients.full_name", "Total=total_amount", "Status=status", "Issued=issued_at",
            "Items=invoice_items", "Payments=payments" },
          "AC", "AC", "",
          { patient, "admission_id|Admission|ref:admissions" }, {},
          { "Add item|AC|pending|+item:invoice_id", "Record payment|AC|pending,partially_paid|+payment:invoice_id",
            "Cancel invoice|AC|pending|status=cancelled" },
          { "pending", "partially_paid", "paid", "cancelled" } },

        { "payments", "billing", "Payment history", "payments", "*,invoices(invoice_number,patients(full_name))", "payment_date.desc",
          { "Date=payment_date", "Invoice=invoices.invoice_number", "Patient=invoices.patients.full_name",
            "Amount=amount", "Method=payment_method", "Reference=payment_reference", "Status=status" },
          "AC", "", "", {}, {}, {}, {} },

        { "billsummary", "billing", "Summary", "", "", "", { "Measure=m", "Value=v" }, "AC", "", "", {}, {}, {}, {} },
        { "reports", "reports", "Reports", "", "", "", { "Measure=m", "Value=v" }, "AC", "", "", {}, {}, {}, {} },

        { "staff", "staff", "Staff", "profiles", "*", "full_name.asc",
          { "Name=full_name", "Role=role", "Phone=phone", "Active=is_active", "User ID=id" },
          "A", "A", "A",
          { "id|User ID from Supabase Authentication*|text", "full_name|Full name*|text",
            "role|Role*|choice:receptionist,doctor,nurse,lab_technician,pharmacist,accountant,admin",
            "phone|Phone|text", "is_active|Active|bool" },
          { "full_name|Full name*|text",
            "role|Role*|choice:receptionist,doctor,nurse,lab_technician,pharmacist,accountant,admin",
            "phone|Phone|text", "is_active|Active|bool" }, {}, {} },

        // Child forms (no page of their own)
        { "medicine", "", "Add medicine", "prescription_items", "", "", {}, "", "AD", "",
          { "medicine_name|Medicine*|text", "dosage|Dosage*|text", "frequency|Frequency*|text",
            "duration|Duration*|text", "quantity|Quantity|int", "instructions|Instructions|text" }, {}, {}, {} },
        { "test", "", "Add test", "lab_order_items", "", "", {}, "", "ADL", "",
          { "lab_test_id|Test*|ref:lab_tests" }, {}, {}, {} },
        { "item", "", "Add invoice item", "invoice_items", "", "", {}, "", "AC", "",
          { "description|Description*|text", "quantity|Quantity*|int", "unit_price|Unit price*|money" }, {}, {}, {} },
        { "payment", "", "Record payment", "payments", "", "", {}, "", "AC", "",
          { "amount|Amount*|money", "payment_method|Payment method*|choice:cash,card,upi,bank_transfer,insurance",
            "payment_reference|Reference|text" }, {}, {}, {} },
    };
    return specs;
}

const ViewSpec *findView(const QString &id)
{
    for (const ViewSpec &spec : viewSpecs())
        if (spec.id == id)
            return &spec;
    return nullptr;
}
