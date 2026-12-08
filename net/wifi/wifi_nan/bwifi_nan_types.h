#ifndef __BWIFI_NAN_TYPES_H__
#define __BWIFI_NAN_TYPES_H__

#ifndef BIT
#define BIT(x) (1U << (x))
#endif

#define BWIFI_NAN_SERVICE_NAME_MAX_SIZE         (255)
#define BWIFI_NAN_SERVICE_FILTER_MAX_SIZE       (255)
#define BWIFI_NAN_SDA_SSI_MAX_SIZE              (255)
#define BWIFI_NAN_SDEA_SSI_MAX_SIZE             (2048)
#define BWIFI_NAN_COMEBACK_COOKIE_MAX_SIZE      (255)
#define BWIFI_NAN_PIN_CODE_SIZE                 (6)
#define BWIFI_NIRA_NONCE_SIZE                   (8)
#define BWIFI_NIRA_TAG_SIZE                     (8)
#define BWIFI_NIK_SIZE                          (BWIFI_NIRA_NONCE_SIZE + BWIFI_NIRA_TAG_SIZE)
#define BWIFI_NAN_PMKID_SIZE                    (16)
#define BWIFI_NAN_PMKID_MAX_COUNT               (16)
#define BWIFI_NAN_CIPHER_SUITE_ID_MAX_COUNT     (16)
#define BWIFI_NAN_KEY_MAX_SIZE                  (32)
#define BWIFI_NDPE_SERVICE_INFO_TLV_MAX_SIZE    (512)

enum bwifi_nan_reason_code
{
    BWIFI_NAN_RC_RESERVED = 0,
    BWIFI_NAN_RC_UNSPECIFIED_REASON = 1,
    BWIFI_NAN_RC_RESOURCE_LIMITATION = 2,
    BWIFI_NAN_RC_INVALID_PARAMETERS = 3,
    BWIFI_NAN_RC_FTM_PARAMTERS_INCAPABLE = 4,
    BWIFI_NAN_RC_NO_MOVEMENT = 5,
    BWIFI_NAN_RC_INVALID_AVAILABILITY = 6,
    BWIFI_NAN_RC_IMMUTABLE_UNACCEPTABLE = 7,
    BWIFI_NAN_RC_SECURITY_POLICY = 8,
    BWIFI_NAN_RC_QOS_UNACCEPTABLE = 9,
    BWIFI_NAN_RC_NDP_REJECTED = 10,
    BWIFI_NAN_RC_NDL_UNACCEPTABLE = 11,
    BWIFI_NAN_RC_RANGING_SCHEDULE_UNACCEPTABLE = 12,
    BWIFI_NAN_RC_PAIRING_BOOTSTRAPPING_REJECTED = 13,
    /* 14 - 255 reserved */
};

enum bwifi_nan_subscribe_type
{
    BWIFI_NAN_SUB_PASSIVE = 0,
    BWIFI_NAN_SUB_ACTIVE = 1,
};

enum bwifi_nan_publish_type
{
    BWIFI_NAN_PUB_UNSOLICITED_ONLY = 0,
    BWIFI_NAN_PUB_SOLICITED_ONLY,
    BWIFI_NAN_PUB_BOTH,
};

enum bwifi_nan_solicited_transmission_type
{
    BWIFI_NAN_SOLICITED_TRANS_TYPE_UNICAST = 0,
    BWIFI_NAN_SOLICITED_TRANS_TYPE_MULTICAST,
};

enum bwifi_nan_awake_dw_interval
{
    BWIFI_NAN_AWAKE_DW_INT_1 = 1,
    BWIFI_NAN_AWAKE_DW_INT_2 = 2,
    BWIFI_NAN_AWAKE_DW_INT_4 = 4,
    BWIFI_NAN_AWAKE_DW_INT_8 = 8,
    BWIFI_NAN_AWAKE_DW_INT_16 = 16,
};

enum bwifi_nan_fsd_function
{
    BWIFI_NAN_FSD_FOLLOW_UP = 0,
    BWIFI_NAN_FSD_GAS, // current not support GAS
};

enum bwifi_nan_service_discovery_flag
{
    BWIFI_NAN_SRV_DISC_SYNC = 0,
    BWIFI_NAN_SRV_DISC_USD, // current not support USD
};

enum bwifi_nan_transmit_priority
{
    BWIFI_NAN_TRANSMIT_PRIORITY_NORMAL = 0,
    BWIFI_NAN_TRANSMIT_PRIORITY_HIGH,
};

enum bwifi_nan_datapath_type
{
    BWIFI_NAN_DATAPATH_NDP_UNICAST = 0,
};

enum bwifi_nan_bootstrapping_method
{
    BWIFI_NAN_OPPORTUNISTIC_BOOTSTRAPPING = BIT(0),
    BWIFI_NAN_PIN_CODE_DISPLAY = BIT(1),
    BWIFI_NAN_PASSPHRASE_DISPLAY = BIT(2),
    BWIFI_NAN_QR_CODE_DISPLAY = BIT(3),
    BWIFI_NAN_NFC_TAG = BIT(4),
    BWIFI_NAN_KEYPAD_PIN_CODE_ONLY = BIT(5),
    BWIFI_NAN_KEYPAD_PASSPHRASE = BIT(6),
    BWIFI_NAN_QR_CODE_SCAN = BIT(7),
    BWIFI_NAN_NFC_READER = BIT(8),
    BWIFI_NAN_SERVICE_MANAGED = BIT(14),
    BWIFI_NAN_BOOTSTRAPPING_HANDSHAKES_SKIPPED = BIT(15),
};

enum bwifi_nan_service_terminated_reason
{
    BWIFI_NAN_SERVICE_TERMINATED_FAILURE,
    BWIFI_NAN_SERVICE_TERMINATED_TIMEOUT,
    BWIFI_NAN_SERVICE_TERMINATED_USER_REQUEST,
};

enum bwifi_nan_bootstrapping_status
{
    BWIFI_NAN_BOOTSTRAPPING_STATUS_ACCEPT = 0,
    BWIFI_NAN_BOOTSTRAPPING_STATUS_REJECT = 1,
    // BWIFI_NAN_BOOTSTRAPPING_STATUS_COMEBACK = 2, // NAN_TODO: comeback shall process internal.
};

enum bwifi_nan_cipher_suite_id
{
    BWIFI_NCS_SK_128 = 1,
    BWIFI_NCS_SK_256 = 2,
    BWIFI_NCS_PK_2WDH_128 = 3,
    BWIFI_NCS_PK_2WDH_256 = 4,
    BWIFI_NCS_GTK_CCMP_128 = 5,
    BWIFI_NCS_GTK_GCMP_256 = 6,
    BWIFI_NCS_PK_PASN_128 = 7,
    BWIFI_NCS_PK_PASN_256 = 8,
};

enum bwifi_nan_cipher_suite_bip_id
{
    BWIFI_NCS_BIP_128 = 0,
    BWIFI_NCS_BIP_256 = 1,
};

enum bwifi_nan_tksa_reply_counter
{
    BWIFI_NAN_TKSA_REPLY_COUNT_4,
    BWIFI_NAN_TKSA_REPLY_COUNT_16,
};

enum bwifi_nan_gtksa_reply_counter
{
    BWIFI_NAN_GTKSA_REPLY_COUNT_4,
    BWIFI_NAN_GTKSA_REPLY_COUNT_16,
};

enum bwifi_nan_akm
{
    BWIFI_NAN_AKM_SAE = 0,
    BWIFI_NAN_AKM_PASN = 1
};

enum bwifi_nan_security_key_type
{
    BWIFI_NAN_SECURITY_KEY_INPUT_PASSPHRASE = 1,
    BWIFI_NAN_SECURITY_KEY_INPUT_PMK,
    BWIFI_NAN_SECURITY_KEY_INPUT_PMKID,
};

enum bwifi_nan_pairing_type
{
    BWIFI_NAN_PAIRING_SETUP,
    BWIFI_NAN_PAIRING_VERIFICATION,
};

enum bwifi_nan_pairing_response_code
{
    BWIFI_NAN_PAIRING_ACCEPT,
    BWIFI_NAN_PAIRING_REJECT,
};

enum bwifi_nan_datapath_security
{
    BWIFI_NDP_NO_SECURITY = 0,
    BWIFI_NDP_TKSA_SUPPORT = BIT(0),
    BWIFI_NDP_GTKSA_SUPPORT = BIT(1),
    BWIFI_NDP_IGTKSA_SUPPORT = BIT(2),
    BWIFI_NDP_BIGTKSA_SUPPORT = BIT(3),
};

enum bwifi_nan_transport_protocol
{
    BWIFI_NAN_TRANSPORT_PROTO_NOT_SET,
    BWIFI_NAN_TRANSPORT_PROTO_TCP,
    BWIFI_NAN_TRANSPORT_PROTO_UDP,
};

enum bwifi_nan_datapath_response_code
{
    BWIFI_NDP_ACCEPT = 0,
    BWIFI_NDP_REJECT
};

struct bwifi_nan_cluster_cfg
{
    /* user defined master preference */
    uint8_t master_preference;
};

struct bwifi_nan_schedule_cfg
{
    uint32_t place_hold; // NAN_TODO:
};

struct bwifi_nan_service_name
{
    /* UTF-8 name string which identifies the service/application */
    uint8_t name[BWIFI_NAN_SERVICE_NAME_MAX_SIZE];
    uint32_t name_len;
};

struct bwifi_nan_service_filter
{
    /* Ordered sequence of <length, value> pairs used to filter */
    uint8_t filter[BWIFI_NAN_SERVICE_FILTER_MAX_SIZE];
    uint32_t filter_len;
};

struct bwifi_nan_service_specific_info
{
    /* ssi is transmitted in service discovery frames and non-security.
     * The maximum length of sda_ssi is 255 bytes.
     * For transmitting larger data volumes, sdea_ssi may be used, which supports a maximum length
     * of 2048 bytes.
     */
    uint8_t sda_ssi[BWIFI_NAN_SDA_SSI_MAX_SIZE];
    uint32_t sda_ssi_len;
    uint8_t sdea_ssi[BWIFI_NAN_SDEA_SSI_MAX_SIZE];
    uint32_t sdea_ssi_len;
};

struct bwifi_nan_identify_resolution_attr
{
    uint8_t nonce[BWIFI_NIRA_NONCE_SIZE];
    uint8_t tag[BWIFI_NIRA_TAG_SIZE];
};

struct bwifi_nan_service_datapath_info
{
    enum bwifi_nan_datapath_type datapath_type;

    /* indicates if security required */
    bool security;

    /* indicates if QoS requirements are present */
    bool qos_required;
};

struct bwifi_nan_service_qos_info
{
    /* an identifier usable by higher layer entities to distinguish data packets for MAC entities,
     * as defined in ieee80211 sepc */
    uint32_t tid;

    /* contains an unsigned integer that specifies the size of service data packets belonging to the stream */
    uint32_t service_data_packet_size;

    /* indicates the average data rate specified at the MAC for transport of packets belonging to the stream */
    uint32_t mean_data_rate;

    /* specifies the latency limit allowed to transport a data packet belonging to the stream */
    uint32_t max_service_interval;
};

struct bwifi_nan_service_security_info
{
    /* One or more Cipher Suite IDs */
    enum bwifi_nan_cipher_suite_id cipher_suite_id[BWIFI_NAN_CIPHER_SUITE_ID_MAX_COUNT];
    uint32_t cipher_suite_id_count;

    /* One or more PMKIDs for NCS-SK cipher suites. */
    uint8_t pmkid[BWIFI_NAN_PMKID_SIZE * BWIFI_NAN_PMKID_MAX_COUNT];
    uint32_t pmkid_count;

    /* Group addressed data frame protection */
    bool group_data_frame_protection;

    /* Group addressed management frame protection */
    bool group_mgmt_frame_protection;
};

struct bwifi_nan_service_pairing_info
{
    /* Indicate whether the pairing setup is enabled */
    bool pairing_setup;

    /* Indicate whether the NPK/NIK caching is enabled */
    bool npk_nik_caching;

    /* Indicate whether the pairing verification is enabled */
    bool pairing_verify;

    /* Supported bootstrapping methods */
    enum bwifi_nan_bootstrapping_method pairing_bootstrapping_method;

    /* Comeback delay, if comeback is required, and only used in config interface */
    uint8_t pairing_bootstrapping_comeback_delay;

    /* Pairing relationship: not paired or already paired, and only used in event interface */
    bool already_paired;

    /* NIRA used for pairing verification, and only used in event interface */
    struct bwifi_nan_identify_resolution_attr nira;
};

struct bwifi_nan_security_key_info
{
    /* Indicate the key type : passphrase, pmk, pmkid.
     * Normally, the passphrase used in paring setup and the pmk/pmkid used in datapath setup.
     */
    enum bwifi_nan_security_key_type key_type;

    /* The content of the key */
    uint8_t key[BWIFI_NAN_KEY_MAX_SIZE];

    /* The length of the key */
    uint32_t key_len;
};

struct bwifi_nan_datapath_security_info
{
    /* A bitmap to indicate whether require security and whether require GTKSA/IGTKSA/BIGTKSA */
    enum bwifi_nan_datapath_security security;

    /* The tksa csid if require security */
    enum bwifi_nan_cipher_suite_id tksa_csid;

    /* The reply counter for tksa if require security */
    enum bwifi_nan_tksa_reply_counter tksa_reply_counter;

    /* The gtksa csid if require GTKSA */
    enum bwifi_nan_cipher_suite_id gtksa_csid;

    /* The reply counter for gtksa if require GTKSA */
    enum bwifi_nan_gtksa_reply_counter gtksa_reply_counter;

    /* The BIP algo of igtksa if require IGTKSA */
    enum bwifi_nan_cipher_suite_bip_id igtksa_csid;

    /* The BIP algo of bigtksa if require BIGTKSA */
    enum bwifi_nan_cipher_suite_bip_id bigtksa_csid;
};

struct bwifi_nan_publish_cfg
{
    struct bwifi_nan_service_name srv_name;

    /* Ordered sequence of <length, value> pairs to be included in the discovery frame */
    struct bwifi_nan_service_filter tx_filter;

    /* Ordered sequence of <length, value> pairs that specify further the response conditions beyond
     * the service name used to filter the subscribe messages
     */
    struct bwifi_nan_service_filter rx_filter;

    /* service specific info */
    struct bwifi_nan_service_specific_info ssi;

    /* Determines the type of Publishing as follows:
     * Unsolicited transmissions only
     * Solicited transmissions only
     * Both unsolicited and solicited transmissions
     */
    enum bwifi_nan_publish_type pub_type;

    /* Determines whether the service is made discoverable to only NAN Devices in close proximity
     * only or to any NAN Devices within range */
    // bool discovery_range;

    /* Determines whether a solicited transmission is a unicast or a multicast transmission */
    enum bwifi_nan_solicited_transmission_type tx_type;

    /* Recommended periodicity of unsolicited transmissions */
    uint32_t announcement_period;

    /* The instance of the publish function can be commanded to run for a given time interval or for
     * on transmission only.
     */
    uint32_t time_to_live;

    /* Determines when Publish related events are generated. Event requests may be generated on each
     * solicited transmission or not at all.
     */
    bool event_conditions;

    /* Zero if matching_filter_tx is equal to matching_filter_rx
     * One if matching_filter_tx is not equal to matching_filter_rx
     */
    uint8_t match_filter_flag;

    /* Zero if NDP setup is not required for the service
     * One if NDP setup is required for the service
     */
    bool data_path_flag;

    /* The interval in units of 512 TUs between two DWs in during which the device supporting the
     * service is awake to transmit or receive corresponding the Service Discovery frames.
     */
    enum bwifi_nan_awake_dw_interval awake_dw_interval;

    /* Zero if Further Service Discovery is not required
     * One if Further Service Discovery is required
     */
    bool further_service_discovery_flag;

    /* An optional parameter that is only present when the @further_service_discovery_flag is set
     * to one.
     */
    enum bwifi_nan_fsd_function fsd_function;

    /* Zero if NAN Synchronization used for Device/Service Discovery
     * One if USD used for Device/Service Discovery
     */
    enum bwifi_nan_service_discovery_flag srv_disc_flag;

    /* datapath_parameters (Optional, and present only if @data_path_flag is set to 1) */
    struct bwifi_nan_service_datapath_info datapath_cfg;

    /* the follow is qos requirements and present only if datapath_cfg->qos_required is set to 1 */
    struct bwifi_nan_service_qos_info datapath_qos_cfg;

    /* security_configuration_parameters */
    struct bwifi_nan_service_security_info security_cfg;

    /* pairing_configuration_parameters */
    struct bwifi_nan_service_pairing_info pairing_cfg;
};

struct bwifi_nan_subscribe_cfg
{
    struct bwifi_nan_service_name srv_name;

    /* Ordered sequence of <length, value> pairs used to filter out received publish discovery
     * messages containing the service name
     */
    struct bwifi_nan_service_filter tx_filter;

    /* Ordered sequence of <length,value> pairs of active subscriptions included in the Discovery frame */
    struct bwifi_nan_service_filter rx_filter;

    /* service specific info */
    struct bwifi_nan_service_specific_info ssi;

    /* Determines the type of Subscribe as follows: Passive, Active */
    enum bwifi_nan_subscribe_type sub_type;

    /* Determines whether subscription services are searched only for NAN Devices in close proximity
     * or in any NAN Devices within range.
     */
    // bool discovery_range;

    /* Recommended periodicity of query transmissions. */
    uint32_t query_period;

    /* The instance of the Subscribe function can be commanded to run for a given time interval or
     * until the first DiscoveryResult event.
     */
    uint32_t time_to_live;

    /* Zero if matching_filter_tx is equal to matching_filter_rx
     * One if matching_filter_tx is not equal to matching_filter_rx
     */
    uint8_t match_filter_flag;

    /* Interval in units of 512 TUs between two DWs during which the device supporting the service
     * is awake to transmit or receive.
     */
    enum bwifi_nan_awake_dw_interval awake_dw_interval;

    /* Zero if NAN Synchronization used for Device/Service Discovery
     * One if USD used for Device/Service Discovery
     */
    enum bwifi_nan_service_discovery_flag srv_disc_flag;

    /* security_configuration_parameters */
    struct bwifi_nan_service_security_info security_cfg;

    /* pairing_configuration_parameters */
    struct bwifi_nan_service_pairing_info pairing_cfg;
};

struct bwifi_nan_transmit_cfg
{
    /* Local publish/subscribe id */
    int local_srv_ins_id;

    /* Peer subscribe/publish id */
    int peer_srv_ins_id;

    /* Peer NMI */
    uint8_t peer_nmi[ETH_ALEN];

    /* Service specific info */
    struct bwifi_nan_service_specific_info ssi;

    /* Priority of the transmissions */
    enum bwifi_nan_transmit_priority priority;
};

struct bwifi_nan_update_publish_cfg
{
    /* local devcie publish id */
    int local_srv_ins_id;

    /* service specific info
     * The new value will override any service specific information previously passed to the Publish
     * or UpdatePublish methods for this instance of the Publish function.
     */
    struct bwifi_nan_service_specific_info ssi;
};

struct bwifi_event_nan_srv_disc_result
{
    /* Local subscribe id */
    int local_srv_ins_id;

    /* Peer publish id */
    int peer_srv_ins_id;

    /* Peer NMI */
    uint8_t peer_nmi[ETH_ALEN];

    /* Service specific info */
    struct bwifi_nan_service_specific_info ssi;

    /* Version of the service specific information corresponding to the Publish instance
     * Optional, and present only if the service_update_indicator field is present in the SDEA of
     * the received publish message*/
    uint8_t service_update_indicator;

    /* Optional and present only if the FSD Required flag is set in the SDEA of the received publish message
     * Zero if Follow-up is used
     * One if GAS is used
     */
    enum bwifi_nan_fsd_function fsd_param;

    /* Optional, and present only if the Data Path Required flag is set in the SDEA of the received
     * publish message
     */
    struct bwifi_nan_service_datapath_info datapath_param;

    /* Security parameters */
    struct bwifi_nan_service_security_info security_param;

    /* Pairing_parameters */
    struct bwifi_nan_service_pairing_info pairing_param;
};

struct bwifi_event_nan_srv_reply
{
    /* Local publish id */
    int local_srv_ins_id;

    /* Peer subscribe id */
    int peer_srv_ins_id;

    /* Peer NMI */
    uint8_t peer_nmi[ETH_ALEN];

    /* Service specific info */
    struct bwifi_nan_service_specific_info ssi;
};

struct bwifi_event_nan_publish_termination
{
    /* Local publish id */
    int local_srv_ins_id;

    /* Reason: timeout, user request or failure */
    enum bwifi_nan_service_terminated_reason reason;
};

struct bwifi_event_nan_subscribe_termination
{
    /* Local subscribe id */
    int local_srv_ins_id;

    /* Reason: timeout, user request or failure */
    enum bwifi_nan_service_terminated_reason reason;
};

struct bwifi_event_nan_srv_receive
{
    /* Local publish or subscribe id */
    int local_srv_ins_id;

    /* Peer subscribe or publish id */
    int peer_srv_ins_id;

    /* Peer NMI */
    uint8_t peer_nmi[ETH_ALEN];

    /* Service specific info */
    struct bwifi_nan_service_specific_info ssi;
};

struct bwifi_nan_bootstrapping_req_cfg
{
    /* Local subscribe id */
    int local_srv_ins_id;

    /* Peer publish id that is passed as part of earlier srv_disc_result event */
    int peer_srv_ins_id;

    /* Peer NMI that is passed as part of earlier srv_disc_result event */
    uint8_t peer_nmi[ETH_ALEN];

    /* Initiator supported bootstrapping method */
    enum bwifi_nan_bootstrapping_method bp_method;

    /* Service specific info */
    struct bwifi_nan_service_specific_info ssi;

    /* Indicates that this is comeback Bootstrapping request */
    uint8_t comeback;

    /* Cookie for the follow up request */
    uint8_t cookie[BWIFI_NAN_COMEBACK_COOKIE_MAX_SIZE];

    /* Cookie for the follow up request */
    uint32_t cookie_len;
};

struct bwifi_event_nan_bootstrapping_indication
{
    /* Local publish id */
    int local_srv_ins_id;

    /* Peer subscribe id */
    int peer_srv_ins_id;

    /* Peer NMI */
    uint8_t peer_nmi[ETH_ALEN];

    /* Bootstrapping session instance id */
    int bp_ins_id;

    /* Initiator supported bootstrapping method */
    enum bwifi_nan_bootstrapping_method bp_method;

    /* Service specific info */
    struct bwifi_nan_service_specific_info ssi;
};

struct bwifi_nan_bootstrapping_resp_cfg
{
    /* Local publish id */
    int local_srv_ins_id;

    /* Peer subscribe id that is passed as part of earlier bootstrapping indication */
    int peer_srv_ins_id;

    /* Peer NMI that is passed as part of earlier bootstrapping indication */
    uint8_t peer_nmi[ETH_ALEN];

    /* Bootstrapping session instance id that is passed as part of earlier bootstrapping indication */
    int bp_ins_id;

    /* Response status : accept or reject */
    enum bwifi_nan_bootstrapping_status status;

    /* Responder supported bootstrapping method */
    enum bwifi_nan_bootstrapping_method bp_method;

    /* Service specific info */
    struct bwifi_nan_service_specific_info ssi;

    /* The delay of bootstrapping in seconds */
    uint32_t come_back_delay;

    /* Cookie for the follow up response */
    uint8_t cookie[BWIFI_NAN_COMEBACK_COOKIE_MAX_SIZE];
    uint32_t cookie_len;
};

struct bwifi_event_nan_bootstrapping_confirm
{
    /* Bootstrapping session instance id */
    int bp_ins_id;

    /* Bootstrapping status: accept or reject */
    enum bwifi_nan_bootstrapping_status status;

    /* The delay of bootstrapping in seconds */
    uint32_t come_back_delay;

    /* Cookie received from the comeback response */
    uint8_t cookie[BWIFI_NAN_COMEBACK_COOKIE_MAX_SIZE];
    uint32_t cookie_len;
};

struct bwifi_nan_pairing_req_cfg
{
    /* Local subscribe id */
    int local_srv_ins_id;

    /* Peer publish id that is passed as part of earlier service discovery result */
    int peer_srv_ins_id;

    /* Peer NMI that is passed as part of earlier service discovery result */
    uint8_t peer_nmi[ETH_ALEN];

    /* Indicate the pairing session is of setup or verification */
    enum bwifi_nan_pairing_type type;

    /* Whether the pairing is opportunistic or password */
    bool is_opportunistic;

    /* Security key info used for the pairing setup or verification */
    struct bwifi_nan_security_key_info key_info;

    /* Whether should cache the negotiated NIK/NPK for future verification */
    uint8_t enable_pairing_cache;

    /* The peer NIRA used for pairing verification that is passed as part of earlier service
     * discovery result.
     */
    struct bwifi_nan_identify_resolution_attr nira;
};

struct bwifi_event_nan_pairing_indication
{
    /* Local publish id */
    int local_srv_ins_id;

    /* Peer subscribe id */
    int peer_srv_ins_id;

    /* Peer NMI */
    uint8_t peer_nmi[ETH_ALEN];

    /* Pairing session instance id */
    int pairing_ins_id;

    /* Indicate the pairing session is setup or verification */
    enum bwifi_nan_pairing_type type;

    /* Whether should cache the negotiated NIK/NPK for future verification */
    uint8_t enable_pairing_cache;

    /* The peer NIRA used for pairing verification. */
    struct bwifi_nan_identify_resolution_attr nira;
};

struct bwifi_nan_pairing_resp_cfg
{
    /* Pairing instance id that is passed as part of earlier pairing indication */
    int pairing_ins_id;

    /* Indicate the pairing session is of setup or verification */
    enum bwifi_nan_pairing_type type;

    /* Response Code indicating ACCEPT/REJECT */
    enum bwifi_nan_pairing_response_code resp_code;

     /* Whether the pairing is opportunistic or password */
    bool is_opportunistic;

    /* Security key info used for the pairing setup or verification */
    struct bwifi_nan_security_key_info key_info;

    /* Whether should cache the negotiated NIK/NPK for future verification */
    uint8_t enable_pairing_cache;

    /* The peer NIRA used for pairing verification that is passed as part of earlier pairing
     * indication.
     */
    struct bwifi_nan_identify_resolution_attr nira;
};

struct bwifi_event_nan_pairing_confirm
{
    /* Pairing session instance id */
    int pairing_ins_id;

    /* Response code indicating ACCEPT/REJECT */
    enum bwifi_nan_pairing_response_code resp_code;

    // uint16_t status_code;

    /* Indicate the pairing session is setup or verification */
    enum bwifi_nan_pairing_type type;

    /* ND-PMKID generate in pairing session and used to datapath setup */
    uint8_t pmkid[BWIFI_NAN_PMKID_SIZE];
    uint32_t pmkid_len;
};

struct bwifi_nan_datapath_req_cfg
{
    /* Local subscribe id */
    int local_srv_ins_id;

    /* Peer publish id that is passed as part of earlier service discovery result */
    int peer_srv_ins_id;

    /* Peer NMI that is passed as part of earlier service discovery result */
    uint8_t peer_nmi[ETH_ALEN];

    /* Initiator security configuration */
    struct bwifi_nan_datapath_security_info sec_cfg;

    /* Initiator key information */
    struct bwifi_nan_security_key_info key_info;

    /* Indicate whether require qos */
    bool qos_required;

    /* Config the qos parameters */
    struct bwifi_nan_service_qos_info qos_cfg;

    /* Indicate the transport layer protocol is tcp or udp */
    enum bwifi_nan_transport_protocol transport_protocol;

    /* Config the transport layer port that transmit to peer in NDPE */
    uint16_t transport_port;

    /* User defined service info tlv that transmit to peer in NDPE */
    uint8_t ndpe_service_info_tlv[BWIFI_NDPE_SERVICE_INFO_TLV_MAX_SIZE];
    uint32_t ndpe_service_info_tlv_len;
};

struct bwifi_event_nan_datapath_indication
{
    /* Local publish id */
    int local_srv_ins_id;

    /* Peer subscribe id */
    int peer_srv_ins_id;

    /* Peer NMI */
    uint8_t peer_nmi[ETH_ALEN];

    /* Datapath session instance id */
    int ndp_ins_id;

    /* Initiator security configration */
    struct bwifi_nan_datapath_security_info sec_cfg;

    /* Initiator transport layer protocol */
    enum bwifi_nan_transport_protocol transport_protocol;

    /* Initiator transport layer port */
    uint16_t transport_port;

    /* Initiator service info tlv in NDPE */
    uint8_t ndpe_service_info_tlv[BWIFI_NDPE_SERVICE_INFO_TLV_MAX_SIZE];
    uint32_t ndpe_service_info_tlv_len;
};

struct bwifi_nan_datapath_resp_cfg
{
    /* Local publish id */
    int local_srv_ins_id;

    /* Peer subscribe id that is passed as part of earlier datapath indication */
    int peer_srv_ins_id;

    /* Peer NMI that is passed as part of earlier datapath indication */
    uint8_t peer_nmi[ETH_ALEN];

    /* Datapath session instance id that is passed as part of earlier datapath indication */
    int ndp_ins_id;

    /* Response Code indicating ACCEPT/REJECT */
    enum bwifi_nan_datapath_response_code resp_code;

    /* Responder security configuration */
    struct bwifi_nan_datapath_security_info sec_cfg;

    /* Responder key information */
    struct bwifi_nan_security_key_info key_info;

    /* Indicate whether require qos */
    bool qos_required;

    /* Config the qos parameters */
    struct bwifi_nan_service_qos_info qos_cfg;

    /* Indicate the transport layer protocol is tcp or udp */
    enum bwifi_nan_transport_protocol transport_protocol;

    /* Config the transport layer port that transmit to peer in NDPE */
    uint16_t transport_port;

    /* User defined service info tlv that transmit to peer in NDPE */
    uint8_t ndpe_service_info_tlv[BWIFI_NDPE_SERVICE_INFO_TLV_MAX_SIZE];
    uint32_t ndpe_service_info_tlv_len;
};

struct bwifi_event_nan_datapath_confirm
{
    /* Datapath session instance id */
    int ndp_ins_id;

    /* Local NDI */
    uint8_t local_ndi[ETH_ALEN];

    /* Peer NDI, required to derive link-local ipv6 address */
    uint8_t peer_ndi[ETH_ALEN];

    /* Response code indicating ACCEPT/REJECT */
    enum bwifi_nan_datapath_response_code resp_code;

    /* Responder transport layer protocol */
    enum bwifi_nan_transport_protocol transport_protocol;

    /* Responder transport layer port */
    uint16_t transport_port;

    /* Peer service info tlv in NDPE */
    uint8_t ndpe_service_info_tlv[BWIFI_NDPE_SERVICE_INFO_TLV_MAX_SIZE];
    uint32_t ndpe_service_info_tlv_len;
};

struct bwifi_nan_datapath_end_cfg
{
    /* Datapath session instance id */
    int ndp_ins_id;
};

struct bwifi_event_nan_datapath_termination
{
    /* Datapath session instance id */
    int ndp_ins_id;
};

struct bwifi_nan_event_cb
{
    /* When an instance of the Subscribe function exists, a DiscoveryResult event is sent for each
     * published service that is found on any remote NAN Device that matches the conditions of the
     * instance based on a received publish message.
     * The same discovey result only generate this event once.
     */
    void (*nan_event_srv_disc_result)(struct bwifi_event_nan_srv_disc_result *arg);

    /* When an instance of the Publish function is active and configured to generate Replied events,
     * a Replied event is sent for each solicited transmission.
     */
    void (*nan_event_srv_replied)(struct bwifi_event_nan_srv_reply *arg);

    /* An instance of the Publish function has stopped and will not be generating any more Published
     * message.
     */
    void (*nan_event_publish_termination)(struct bwifi_event_nan_publish_termination *arg);

    /* An instance of the Subscribe function has stopped and will not be generating any more
     * DiscoveryResult Events.
     */
    void (*nan_event_subscribe_termination)(struct bwifi_event_nan_subscribe_termination *arg);

    /* A Receive event is sent On each follow-up message that is received with a Service ID for
     * which an instance of the Publish function or the Subscribe function exists.
     */
    void (*nan_event_received)(struct bwifi_event_nan_srv_receive *arg);

    /* Generated when an instance of Publish received a follow-up frame that request bootstrapping */
    void (*nan_event_bootstrapping_indication)(struct bwifi_event_nan_bootstrapping_indication *arg);

    /* Generated to bootstrapping initiator to notify the completed of bootstrapping */
    void (*nan_event_bootstrapping_confirm)(struct bwifi_event_nan_bootstrapping_confirm *arg);

    /* Generated when a instance of Publish received an auth frame that request pairing */
    void (*nan_event_pairing_indication)(struct bwifi_event_nan_pairing_indication *arg);

    /* Generated to both pairing initiator and responder to notify the completed of pairing */
    void (*nan_event_pairing_confirm)(struct bwifi_event_nan_pairing_confirm *arg);

    /* Generated when a instance of Publish received an NAF that request datapath setup */
    void (*nan_event_datapath_indication)(struct bwifi_event_nan_datapath_indication *arg);

    /* Generated to both datapath initiator and responder to notify the completed of datapath setup */
    void (*nan_event_datapath_confirm)(struct bwifi_event_nan_datapath_confirm *arg);

    /* Generated to notify a datapath terminate NAF is received */
    void (*nan_event_datapath_termination)(struct bwifi_event_nan_datapath_termination *arg);
};

/**
 * struct bwifi_event_nan_storage - NAN persistent storage event payload.
 *
 * The storage events are pure notifications in the event + command pattern:
 * they only tell the host-side user layer that the protocol stack needs a
 * storage load (READ) or persist (WRITE). The image data itself is exchanged
 * over the rpmsg mgmt channel by value through the HAL commands
 * nan_storage_get()/nan_storage_set() (IF_RMPSG_MGMT_NAN_STORAGE_GET/SET),
 * so no cross-core shared pointer is carried in the event.
 *
 *  - EVENT_NAN_STORAGE_READ: host loads the persisted data from its storage
 *    backend, then pushes the image into the protocol stack via
 *    nan_storage_set().
 *  - EVENT_NAN_STORAGE_WRITE: host pulls the protocol stack image via
 *    nan_storage_get(), then persists it through the storage backend.
 *
 * The user layer storage ops are invoked directly in the event handler; the
 * storage events are NOT exposed in struct bwifi_nan_event_cb.
 */
struct bwifi_event_nan_storage
{
    /* Reserved. Image data is exchanged via HAL nan_storage_get/set. */
    uint32_t len;
};

/**
 * struct bwifi_nan_storage_ops - NAN persistent storage file operations.
 *
 * The NAN protocol stack keeps the paired device NIK/NPK information persistent
 * so that the pairing relationship can survive a reboot. The data is stored as
 * a single logical file named "nan_storage". The user layer provides the actual
 * file backend (real filesystem, flash section emulation, KVDB, etc.) by filling
 * this structure and registering it through bwifi_nan_init().
 *
 * The ops stay in the user layer: they are NOT delivered into the protocol
 * stack. The protocol stack accesses a shared memory image and requests the
 * load/persist through the internal storage events (EVENT_NAN_STORAGE_READ /
 * EVENT_NAN_STORAGE_WRITE). The user layer event handler (bwifi_nan_event_handler)
 * invokes these ops directly, which avoids cross-core function pointer access.
 *
 * Typical usage in the event handler:
 *   READ : open(path, &h, &size) -> read(h, image, size, &rd) -> close(h)
 *   WRITE: open(path, &h, &size) -> write(h, image, used, &wr) -> flush(h)
 *          -> close(h)
 *
 * All callbacks run in the context of the NAN event handler and shall not
 * block for a long time. Return 0 on success, others on failure.
 */
struct bwifi_nan_storage_ops
{
    /* Open/create the NAN storage file.
     * @path: the logical file name used by the NAN module (always
     *        "nan_storage"); the backend maps it to its own storage.
     * @handle: [out] backend file handle, kept by the caller and passed to the
     *          read/write/flush/close callbacks.
     * @size: [out] the current file size in bytes (0 for a new/empty file).
     * Returns: 0 on success, others on failure. */
    int (*open)(const char *path, void **handle, uint32_t *size);

    /* Read up to @len bytes from the file.
     * @rd: [out] the number of bytes actually read.
     * Returns: 0 on success, others on failure. */
    int (*read)(void *handle, uint8_t *buff, uint32_t len, uint32_t *rd);

    /* Write @len bytes to the file.
     * @wr: [out] the number of bytes actually written.
     * Returns: 0 on success, others on failure. */
    int (*write)(void *handle, const uint8_t *buff, uint32_t len, uint32_t *wr);

    /* Flush buffered data to the non-volatile media (e.g. flash).
     * Returns: 0 on success, others on failure. */
    int (*flush)(void *handle);

    /* Close the file handle. Returns: 0 on success, others on failure. */
    int (*close)(void *handle);
};
#endif /* __BWIFI_NAN_TYPES_H__ */
