SkyLink: A Multi-Channel Fail-Safe Telemetry and Flight Data Logging System for UAVs and Experimental Aircraft
Glossary
    • SkyLink: the multi-channel, fail-safe telemetry system

    • UAV: unmanned Air Vehicle, aircraft such as quadcopters that are remotely operated

    • Experimental aircraft: any aircraft that does not hold a standard, fully approved airworthiness certificate issued by an aviation authority.


Introduction

SkyLink is a multi-channel, fail-safe telemetry system designed for UAVs and experimental aircraft. It enables real-time monitoring of critical flight parameters, maintains reliable communication between aircraft and ground operators, and provides comprehensive flight data logging for analysis and investigation purposes.
Objectives
    • To develop a fail-safe telemetry architecture for UAVs and experimental aircraft.
    • To provide automatic switching between multiple communication channels during link failures.
    • To enable continuous monitoring of critical flight parameters.
    • To implement centralized flight-data logging for analysis and investigation.
    • To provide real-time alerts for abnormal operating conditions.
    • To demonstrate the feasibility of the proposed architecture through a working prototype.

The Problem
Unmanned Aerial Vehicles (UAVs) and experimental aircraft are becoming increasingly common in research, agriculture, surveying, inspection, and recreational aviation. However, many of these platforms rely on a single telemetry link and limited onboard monitoring systems. If the communication link fails, critical flight information such as attitude, altitude, heading, and system health may no longer be available to the operator.
This creates two major problems. First, the operator may lose situational awareness during flight, increasing the risk of accidents. Second, if a crash occurs, there may be insufficient flight data available to determine the cause of the failure. Unlike commercial aircraft, many small UAVs and experimental aircraft do not carry advanced flight data recorders or redundant telemetry systems.
Studies1 have identified communication failures, sensor failures, software faults, and mechanical failures as major contributors to UAV accidents. Lost telemetry links can prevent operators from monitoring aircraft health and responding appropriately to developing failures. Reliable telemetry and logging are therefore essential for improving flight safety and post-incident investigation.
For example, consider an experimental aircraft performing a test flight. If the primary telemetry link fails while the aircraft is experiencing excessive vibration or abnormal attitude changes, ground operators may lose access to critical information needed to assess the situation. Similarly, a UAV operating beyond visual range may suffer a communication failure, leaving operators unaware of developing faults until control is lost.
Investigators have repeatedly highlighted the importance of flight recording systems. In several aircraft accidents2, the absence or failure of recording equipment significantly limited investigators' ability to determine what happened, reducing opportunities to improve future safety.
The Solution
To address these challenges, this project proposes a multi-channel, fail-safe telemetry and logging system that combines wireless telemetry, redundant communication paths, data logging, flight monitoring, and anomaly detection. The system is designed to improve reliability, maintain telemetry availability during link failures, and preserve flight data for analysis after an incident.
The project does not attempt to replace certified avionics systems. Instead, it demonstrates a low-cost proof-of-concept architecture for resilient telemetry, flight monitoring, and data recording that can support the development and testing of UAVs and experimental aircraft.
The proposed system consists of an onboard avionics unit, a ground server, and a ground monitoring station. During flight, the onboard unit continuously gathers information from various sensors and aircraft subsystems, including attitude, altitude, heading, acceleration, structural loading, and system status. This information is processed and transmitted to the ground station in real time.
To improve reliability, the system utilizes two or more independent communication channels. The avionics unit continuously monitors link availability and quality, automatically switching to an alternate communication channel whenever the primary channel becomes unavailable. This ensures that telemetry remains available even in the presence of signal interference, equipment failures, or communication disruptions.
All telemetry received from the aircraft is stored by the ground server, creating a complete flight log that can be reviewed after the mission. The recorded data can be used for performance evaluation, troubleshooting, accident investigation, and system development. By maintaining a detailed history of flight parameters, operators and developers gain valuable insight into aircraft behavior and system performance.
The system also incorporates real-time health and safety monitoring. Telemetry data is continuously analyzed to identify potentially hazardous conditions such as excessive structural loads, abnormal aircraft attitudes, unusual accelerations, communication failures, sensor malfunctions, or other signs of developing faults. When abnormal conditions are detected, alerts can be generated and presented to the operator through the ground station interface.
A graphical ground station application provides a real-time view of aircraft status through telemetry displays, attitude indicators, system status panels, link monitoring, and flight data visualization tools. This enables operators to maintain situational awareness throughout the flight while simultaneously creating a permanent record of aircraft performance.
The proposed architecture follows a layered reliability approach. Communication redundancy helps prevent total telemetry loss, continuous ground-based logging preserves critical flight information, and real-time monitoring provides early warning of abnormal conditions. Together, these features improve operational awareness, support aircraft development and testing, and assist in post-flight analysis and incident investigation.
A prototype of the system has been developed using embedded hardware, wireless communication modules, navigation sensors, and a custom telemetry dashboard. The prototype demonstrates the feasibility of the proposed architecture while providing a foundation for future implementation in more advanced UAV and experimental aircraft platforms.
SWOT Analysis
Strengths
    • Redundant Communication Architecture: The use of multiple independent communication channels improves reliability and reduces the likelihood of complete telemetry loss.
    • Real-Time Monitoring: Continuous monitoring of flight parameters enables operators to maintain situational awareness throughout the flight.
    • Ground-Based Flight Logging: All received telemetry is stored on the ground server, allowing detailed post-flight analysis and investigation.
    • Automatic Failover Capability: The system can switch between available communication channels without operator intervention.
    • Modular Design: The architecture can be adapted to different UAVs and experimental aircraft with minimal modification.
    • Low-Cost Implementation: The concept can be implemented using commercially available hardware, making it accessible to researchers, educational institutions, and small aircraft developers.
    • Scalability: The architecture can be expanded to include additional sensors, communication systems, and monitoring functions.
Weaknesses
    • Dependence on Ground Infrastructure: Flight data logging relies on successful transmission to the ground server. A complete loss of all communication channels may result in data loss.
    • Limited Prototype Scope: The current prototype demonstrates the core concepts but does not represent a fully certified aviation-grade system.
    • Sensor Accuracy Limitations: The quality of monitoring depends on the accuracy, calibration, and reliability of onboard sensors.
    • Increased System Complexity: Managing multiple communication channels and monitoring functions increases software and hardware complexity.
    • Power Consumption: Additional sensors, communication equipment, and processing requirements may increase aircraft power consumption.
    • Dependence on Sensor Availability: Loss or malfunction of critical sensors may reduce the effectiveness of monitoring and anomaly detection.


Opportunities
    • Growing UAV Industry: The rapid expansion of UAV applications in agriculture, surveying, logistics, infrastructure inspection, and research creates demand for reliable telemetry solutions.
    • Experimental Aircraft Development: Aircraft designers and researchers can benefit from improved monitoring and data collection during testing.
    • Integration with Predictive Maintenance: Future versions could analyse long-term trends to identify developing faults before failures occur.
    • Cloud-Based Analytics: Flight logs could be uploaded to cloud platforms for advanced analysis, visualization, and fleet management.
    • Search and Recovery Support: Logged telemetry could assist in locating lost aircraft and reconstructing flight paths after incidents.
    • Educational Applications: The system can serve as a practical platform for teaching avionics, telemetry, networking, and embedded systems.
    • Competing Technologies: Commercial telemetry and flight monitoring solutions may offer advanced features and established reliability, ultimately leading to overall improvement for the industry.
Threats
    • Communication Interference: Radio-frequency interference, signal obstruction, or environmental conditions may degrade communication performance.
    • Cybersecurity Risks: Unauthorized access to telemetry systems could compromise data integrity or system reliability.
    • Regulatory Requirements: Aviation regulations may impose restrictions on communication systems and operational deployment.
    • Hardware Failures: Sensor failures, communication module failures, or power system issues may affect system performance.
    • Environmental Factors: Extreme temperatures, vibration, moisture, and electromagnetic interference can affect system operation.
Conclusion
The developed telemetry architecture demonstrates that reliable aircraft monitoring can be achieved through the combination of communication redundancy, real-time telemetry transmission, and centralized flight data logging. By providing multiple communication paths and automatic failover mechanisms, the system reduces the risk of complete telemetry loss during flight and ensures that critical information remains available to ground operators.
The proposed design also enables the continuous collection and storage of flight data, allowing aircraft developers and operators to analyse system performance, identify faults, and investigate incidents more effectively. The integration of health monitoring and anomaly detection further improves situational awareness by providing early indication of abnormal operating conditions.
The prototype successfully validates the core concepts of the proposed architecture and demonstrates the feasibility of implementing a fail-safe telemetry system using affordable and accessible technology. Although further development would be required for deployment in operational aircraft, the project establishes a strong foundation for future telemetry, monitoring, and safety systems intended for UAVs and experimental aircraft.
Overall, the project shows that a multi-channel telemetry approach can significantly improve reliability, fault visibility, and post-flight analysis capabilities, making it a promising approach for improving telemetry reliability, operational awareness, and flight-data availability in UAV and experimental aircraft operations.
References: 
    1. R. H. Chao, et al., "Study on Sensors and Measurements for UAV Safety," Sensors, vol. 21, no. 24, 2021. Available: https://pmc.ncbi.nlm.nih.gov/articles/PMC8704263/
    2. National Transportation Safety Board (NTSB), "Aircraft Accident Report: Learjet 24B Loss of Control Accident Investigation." Available through the NTSB accident database and investigation archives.
    3. Public reports and investigation coverage regarding the 2025 Air One eVTOL prototype crash in Florida.
    4. Federal Aviation Administration (FAA), guidance and publications relating to experimental aircraft operations and safety monitoring systems.
    5. Documentation and technical references related to telemetry systems, flight-data recording systems, and UAV ground-control architectures.




